#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace rift {
// Monophonic chromatic tuner. The audio thread only low-passes and decimates
// the dry channels. The editor estimates pitch from a recent window at 30 Hz.
class Tuner {
    static constexpr int history=4096, maxWindow=1680, maxLag=480;
    struct Pair {float left,right;};
    struct Cursor {uint32_t session,total;};
    static_assert(std::atomic<Pair>::is_always_lock_free && std::atomic<Cursor>::is_always_lock_free);
    static_assert(std::atomic<float>::is_always_lock_free && std::atomic<uint32_t>::is_always_lock_free);
    std::array<std::atomic<Pair>,history> ring{};
    std::atomic<Cursor> published{Cursor{}};
    std::atomic<uint32_t> session{0};
    std::atomic<float> analyseRate{12000.f};

    // Audio thread only.
    uint32_t writer=0,total=0;
    int factor=4,phase=0;
    float alpha=.25f;
    struct Filter {
        float a=0,b=0,c=0,d=0;
        float tick(float x,float k) noexcept {
            if(!std::isfinite(x))x=0;
            a+=k*(std::clamp(x,-4.f,4.f)-a); b+=k*(a-b); c+=k*(b-c); d+=k*(c-d);
            return d;
        }
    } lowL,lowR;

    // Normalised autocorrelation with a parabolic peak fit. Choose the first
    // strong period to avoid octave errors on harmonic-rich guitar strings.
    static float frequency(float* x,int n,float rate) noexcept {
        float mean=0;
        for(int i=0;i<n;++i)mean+=x[i];
        mean/=float(n);
        float recent=0;
        for(int i=0;i<n;++i){
            x[i]-=mean;
            if(i>=n*3/4)recent+=x[i]*x[i];
        }
        if(recent<n*2.5e-8f)return 0; // approximately -70 dBFS
        const int lo=int(rate/1440.f),hi=std::min(maxLag,int(rate/26.f)+1);
        std::array<float,maxLag+2> score{};
        // Reuse window energies for the overlapping lags. Four independent
        // dot products shorten the dependency chain on the editor thread.
        std::array<double,maxWindow+1> power;
        power[0]=0;
        for(int i=0;i<n;++i)power[i+1]=power[i]+double(x[i])*x[i];
        for(int lag=lo-1;lag<=hi+1;++lag){
            const double xx=power[n]-power[lag],yy=power[n-lag];
            double a=0,b=0,c=0,d=0;
            int i=lag;
            for(;i+3<n;i+=4){
                a+=double(x[i])*x[i-lag];b+=double(x[i+1])*x[i+1-lag];
                c+=double(x[i+2])*x[i+2-lag];d+=double(x[i+3])*x[i+3-lag];
            }
            double xy=(a+b)+(c+d);
            for(;i<n;++i)xy+=double(x[i])*x[i-lag];
            score[lag]=float(xy/std::sqrt(std::max(1.e-24,xx*yy)));
        }
        auto fit=[&](int i){
            const auto left=score[i-1],centre=score[i],right=score[i+1];
            const float dx=.5f*(right-left)/std::max(1.e-9f,2*centre-left-right);
            return Pair{float(i)+dx,centre+.25f*(right-left)*dx};
        };
        auto peak=[&](int i){return score[i]>score[i-1] && score[i]>=score[i+1];};
        float best=0;
        for(int i=lo;i<=hi;++i)if(peak(i))best=std::max(best,fit(i).right);
        if(best<.77f)return 0;
        for(int i=lo;i<=hi;++i){
            if(!peak(i))continue;
            const auto candidate=fit(i);
            if(candidate.right<best*.95f)continue;
            float period=candidate.left;
            // Refine short periods across multiple cycles for sub-cent resolution.
            if(period<rate*.01f){
                const int cycles=int(rate*.02f/period);
                const int predicted=int(std::lround(period*cycles));
                int k=predicted;
                for(int j=predicted-2;j<=predicted+2;++j)if(score[j]>score[k])k=j;
                if(peak(k) && fit(k).right>.85f)period=fit(k).left/cycles;
            }
            const float hz=rate/period;
            return hz>=26 && hz<=1440 ? hz : 0;
        }
        return 0;
    }
public:
    struct Reading {
        uint32_t frame=0;
        float hz=0;
        int midi=0;
        float cents=0;
        const char* name()const noexcept{
            static constexpr const char* notes[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
            return notes[midi%12];
        }
        int octave()const noexcept{return midi/12-1;}
    };
    void prepare(double sr) noexcept {
        const double rate=std::clamp(sr,8000.,384000.);
        factor=int(std::ceil(rate/12000.));
        alpha=float(1.-std::exp(-6.283185307179586*2300./rate));
        published.store(Cursor{});
        analyseRate.store(float(rate/factor));
        session.fetch_add(2); // invalidate old windows, preserve editor state
    }
    void enable(bool on) noexcept {
        if(on)session.fetch_or(1u);
        else session.fetch_and(~1u);
        if(!on)session.fetch_add(2);
    }
    bool enabled()const noexcept {return (session.load()&1u)!=0;}
    void push(const float* left,const float* right,int count) noexcept {
        const auto id=session.load();
        if(!(id&1u))return;
        if(writer!=id){writer=id;phase=0;total=0;lowL={};lowR={};}
        const auto before=total;
        for(int i=0;i<count;++i){
            float a=lowL.tick(left[i],alpha),b=right?lowR.tick(right[i],alpha):a;
            if(++phase!=factor)continue;
            phase=0;
            ring[total%history].store({a,b},std::memory_order_relaxed);
            // Bound the unpublished span for oversized offline callbacks.
            if((++total&127u)==0)published.store({id,total},std::memory_order_release);
        }
        if(total!=before&&(total&127u))published.store({id,total},std::memory_order_release);
    }
    // Message thread. No waiting, even if a host is rendering faster than real time.
    Reading read() const noexcept {
        const auto end=published.load(std::memory_order_acquire);
        if(!(end.session&1u)||end.session!=session.load())return {};
        const float rate=analyseRate.load();
        const int n=std::min(maxWindow,int(rate*.14f));
        if(end.total<uint32_t(n))return {};
        std::array<float,maxWindow> l,r;
        double lsum=0,rsum=0,lp=0,rp=0;
        for(int i=0;i<n;++i){
            auto pair=ring[(end.total-n+i)%history].load(std::memory_order_relaxed);
            l[i]=pair.left;r[i]=pair.right;
            lsum+=l[i]; rsum+=r[i]; lp+=l[i]*l[i]; rp+=r[i]*r[i];
        }
        const auto now=published.load(std::memory_order_acquire);
        if(now.session!=end.session||now.total-end.total>=history-uint32_t(n)-128u||session.load()!=end.session)return {};
        // Track the louder side. Summing a stereo DI could cancel opposite polarities.
        const float hz=frequency(lp-lsum*lsum/n>=rp-rsum*rsum/n?l.data():r.data(),n,rate);
        if(hz==0)return {end.total};
        const float key=69.f+12.f*std::log2(hz/440.f);
        const int midi=int(std::lround(key));
        return {end.total,hz,midi,(key-midi)*100.f};
    }
};
}
