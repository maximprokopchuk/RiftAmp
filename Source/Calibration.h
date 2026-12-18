#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace rift {
// A single audio-thread writer publishes one complete, generation-tagged UI
// snapshot per block. An editor can disappear or cancel while a block is running.
class InputCalibration {
public:
    static constexpr int seconds=10, windowsPerSecond=50;
    static constexpr int minTenths=-120, maxTenths=90;
    static constexpr float reference=-24.f;
    enum Status : uint8_t { ready=101, insufficient, clipping, invalid };
    struct Report {
        uint32_t token=0;
        int16_t peakTenths=-960;
        int8_t trimTenths=0;
        uint8_t progress=0; // 0..100 while measuring, then Status
    };
    static_assert(sizeof(Report)==8 && std::atomic<Report>::is_always_lock_free);
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    uint32_t start() noexcept {
        // Odd requests measure, even requests cancel. Only the editor starts.
        auto id=request.load();
        while(!request.compare_exchange_weak(id,(id+1u)|1u)){}
        return (id+1u)|1u;
    }
    void cancel() noexcept {
        auto id=request.load();
        while((id&1u)!=0 && !request.compare_exchange_weak(id,id+1u)){}
    }
    void preview(uint32_t token,bool enabled) noexcept {
        previewId.store(enabled?token:0u);
    }
    float gainDb(float applied) const noexcept {
        const auto id=previewId.load();
        if(id!=0){
            auto r=read(id);
            if(r.progress==ready)return .1f*r.trimTenths;
        }
        return applied;
    }
    bool current(uint32_t token) const noexcept {
        return (token&1u)!=0 && request.load()==token;
    }
    Report read(uint32_t token) const noexcept {
        auto r=published.load();
        return r.token==token && current(token) ? r : Report{};
    }
    void prepare(double rate) noexcept {
        cancel();
        sampleRate=std::max(1,int(std::lround(rate)));
    }
    void process(const float* left,const float* right,int n) noexcept {
        auto id=request.load();
        if(!(id&1u))return;
        if(local.token!=id){
            local={};local.token=id;
            frames=windows=active=0;peak=0;clearWindow();
        }
        if(local.progress>=ready)return;
        for(int i=0;i<n;++i){
            const float a=left[i],b=right?right[i]:a;
            if(!std::isfinite(a)||!std::isfinite(b)){local.progress=invalid;break;}
            peak=std::max({peak,std::abs(a),std::abs(b)});
            if(peak>=.999f){local.progress=clipping;break;}
            sum[0]+=a;sum[1]+=b;
            squares[0]+=double(a)*a;squares[1]+=double(b)*b;
            ++inWindow;
            // Rational boundaries keep a ten-second run sample-accurate even
            // when the sample rate isn't divisible by 50.
            if(++frames*windowsPerSecond<(windows+1)*sampleRate)continue;
            double power=0;
            for(int c=0;c<2;++c){
                const double mean=sum[c]/inWindow;
                power=std::max(power,squares[c]/inWindow-mean*mean);
            }
            // Ignore near-silence and DC. The louder channel wins, so a DI on
            // one side or an inverted stereo pair doesn't lose level.
            if(power>=3.981071706e-6)levels[active++]=float(power); // -54 dBFS
            clearWindow();
            if(++windows==int(levels.size())){finish();break;}
            local.progress=uint8_t(windows*100/int(levels.size()));
        }
        local.peakTenths=int16_t(std::lround(200*std::log10(std::clamp(peak,1.585e-5f,1.f))));
        published.store(local);
    }
private:
    void clearWindow() noexcept {sum={};squares={};inWindow=0;}
    void finish() noexcept {
        if(active<75){local.progress=insufficient;return;}
        // Fixed storage, no allocation, locks, audio retention or lookahead.
        std::sort(levels.begin(),levels.begin()+active);
        const float strongDb=10*std::log10(levels[(9*active-1)/10]);
        float db=reference-strongDb;
        // Don't drive the measured peak above -1 dBFS with a positive trim.
        const float headroom=std::max(0.f,-1.f-20*std::log10(peak));
        db=std::min(db,std::floor(10*headroom)*.1f);
        local.trimTenths=int8_t(std::clamp(int(std::lround(db*10)),minTenths,maxTenths));
        local.progress=ready;
    }
    std::atomic<uint32_t> request{0},previewId{0};
    std::atomic<Report> published{Report{}};
    Report local;
    int sampleRate=48000,frames=0,windows=0,active=0,inWindow=0;
    std::array<double,2> sum{},squares{};
    std::array<float,seconds*windowsPerSecond> levels{};
    float peak=0;
};
}
