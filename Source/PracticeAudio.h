#pragma once
#include "Impulse.h"
#include <atomic>
#include <memory>

namespace rift::practice {
struct Frame {float l=0,r=0;};
enum class Action {none,pedal,stop,clear,play};
enum class Mode {empty,recording,playing,dubbing,stopped};

// Single audio owner. A footswitch or the UI posts one command for the next block.
// Capture the amp output alone so changes to the amp affect only new layers.
class Looper {
    std::vector<Frame> data;
    std::atomic<Action> command{Action::none};
    Mode state=Mode::empty;
    Action deferred=Action::none;
    int barOffset=-1;
    int pos=0,length=0,sr=0;
    float gain=.8f;
    void change(Mode next)noexcept{
        state=next;
        if(next==Mode::empty)length=0;
        if(next==Mode::empty||next==Mode::stopped)pos=0;
    }
    void publish()noexcept{frames=length;cursor=pos;mode=state;}
public:
    static constexpr int seconds=60;
    std::atomic<Mode> mode{Mode::empty};
    std::atomic<int> frames{0},cursor{0},sampleRate{0};
    std::atomic<float> level{.8f};
    std::atomic<bool> snapToBar{false},waiting{false};
    // Supplied by the standalone drum clock on the audio thread, before process.
    void setBarOffset(int frames)noexcept{barOffset=frames;}
    void request(Action c)noexcept{command=c;}
    void suspend()noexcept{
        command=Action::none;deferred=Action::none;barOffset=-1;waiting=false;
        change(length?Mode::stopped:Mode::empty);
        publish();
    }
    void prepare(int rate){
        if(sr!=rate){
            sr=rate;sampleRate=sr;data.resize(size_t(sr)*seconds);
            change(Mode::empty);
        }
        suspend();
    }
    void process(float* l,float* r,int n,bool input)noexcept{
        if(data.empty()||n<=0)return;
        auto c=command.exchange(Action::none);
        const int offset=snapToBar.load()?barOffset:-1;barOffset=-1;
        if(offset<0)deferred=Action::none;
        if(c==Action::stop || c==Action::clear)deferred=Action::none;
        else{
            if(c!=Action::none)deferred=(deferred==c?Action::none:c);
            c=Action::none;
            if(deferred!=Action::none){
                if(offset<n){
                    if(offset>0){
                        span(l,r,offset,input,Action::none);
                        l+=offset;r+=offset;n-=offset;
                    }
                    c=deferred;deferred=Action::none;
                }
            }
        }
        waiting=deferred!=Action::none;
        span(l,r,n,input,c);
        publish();
    }
private:
    void span(float* l,float* r,int n,bool input,Action c)noexcept{
        if(c==Action::clear)change(Mode::empty);
        if(c==Action::stop)change(length?Mode::stopped:Mode::empty);
        if(c==Action::play&&length)change(Mode::playing);
        if(c==Action::pedal){
            switch(state){
                case Mode::empty: if(input)change(Mode::recording);break;
                case Mode::stopped: change(Mode::playing);break;
                case Mode::playing: if(input)change(Mode::dubbing);break;
                default: change(Mode::playing);break;
            }
        }
        if(!input&&state==Mode::recording)change(length?Mode::playing:Mode::empty);
        if(!input&&state==Mode::dubbing)change(Mode::playing);
        const float target=level.load();
        const int fade=std::max(1,sr/500);
        for(int i=0;i<n;++i){
            if(state==Mode::recording){
                data[length++]={l[i],r[i]};
                if(length==int(data.size()))change(Mode::playing);
            }else if(state==Mode::playing||state==Mode::dubbing){
                if(!length){change(Mode::empty);break;}
                auto& f=data[pos];
                const auto edge=std::min(pos,length-1-pos);
                const float taper=length<fade*2?1.f:std::min(1.f,float(edge)/fade);
                gain+=.005f*(target-gain);
                const Frame prior=f;
                if(state==Mode::dubbing){
                    f.l=std::clamp(f.l+l[i],-1.f,1.f);
                    f.r=std::clamp(f.r+r[i],-1.f,1.f);
                }
                l[i]+=prior.l*gain*taper;r[i]+=prior.r*gain*taper;
                if(++pos>=length)pos=0;
            }else break;
        }
    }
};

struct Track {
    static constexpr size_t limitBytes=192u<<20,limitFrames=24000000;
    std::vector<Frame> data;
    std::uint64_t revision=0;
    int sr=0;
    std::array<float,512> peaks{};
    // Offline only. Reject broken or unsupported RIFF spans before allocating.
    bool decode(const void* bytes,size_t length,std::string& error){
        using ir::detail::read32;using ir::detail::read16;
        auto fail=[&](const char* reason){error=reason;return false;};
        if(!bytes||length<44||length>limitBytes)return fail("Choose a WAV up to 192 MiB.");
        auto p=static_cast<const std::uint8_t*>(bytes);
        if(std::memcmp(p,"RIFF",4)||std::memcmp(p+8,"WAVE",4)||read32(p+4)!=length-8)
            return fail("Expected a complete RIFF/WAVE file.");
        const std::uint8_t *fmt=nullptr,*samples=nullptr;
        size_t fmtSize=0,sampleBytes=0;
        for(size_t pos=12;pos<length;){
            if(length-pos<8)return fail("Incomplete WAV chunk.");
            auto tag=p+pos;const size_t size=read32(tag+4);pos+=8;
            if(size>length-pos)return fail("Truncated WAV chunk.");
            if(!std::memcmp(tag,"fmt ",4)){
                if(fmt)return fail("Duplicate WAV format.");
                fmt=p+pos;fmtSize=size;
            }else if(!std::memcmp(tag,"data",4)){
                if(samples)return fail("Multiple audio chunks.");
                samples=p+pos;sampleBytes=size;
            }
            pos+=size+(size&1u);
        }
        if(fmtSize<16||!sampleBytes)return fail("Missing WAV format or audio.");
        unsigned type=read16(fmt),ch=read16(fmt+2),rate=read32(fmt+4),bits=read16(fmt+14);
        if(type==0xfffe){
            constexpr std::uint8_t suffix[]={0,0,16,0,128,0,0,170,0,56,155,113};
            if(fmtSize<40||read16(fmt+16)<22||std::memcmp(fmt+28,suffix,sizeof suffix))
                return fail("Invalid WAV format.");
            type=read32(fmt+24);
        }
        if(!(ch==1||ch==2)||rate<8000||rate>192000||
           !((type==1&&(bits==16||bits==24||bits==32))||(type==3&&bits==32)))
            return fail("Use mono or stereo WAV, PCM 16/24/32 or float32, 8 to 192 kHz.");
        const auto stride=ch*bits/8;
        if(stride!=read16(fmt+12)||read32(fmt+8)!=rate*stride||sampleBytes%stride)
            return fail("Invalid WAV frame size.");
        const size_t count=sampleBytes/stride;
        if(count>limitFrames)return fail("Too long. Use up to 24 million frames (8:20 at 48 kHz).");
        sr=int(rate);data.resize(count);peaks.fill(0);
        for(size_t i=0;i<count;++i){
            float v[2]{};
            for(unsigned c=0;c<ch;++c,samples+=bits/8){
                if(type==3){
                    auto word=read32(samples);std::memcpy(&v[c],&word,4);
                    if(!std::isfinite(v[c])||std::abs(v[c])>64)return fail("Invalid float audio.");
                }else{
                    auto word=std::uint32_t(read16(samples));
                    if(bits>=24)word|=std::uint32_t(samples[2])<<16;
                    if(bits==32)word|=std::uint32_t(samples[3])<<24;
                    const auto sign=std::uint32_t(1)<<(bits-1);
                    v[c]=float(std::int64_t(word)-((word&sign)?(std::int64_t(1)<<bits):0))/float(sign);
                }
            }
            data[i]={v[0],v[ch-1]};
            auto& bin=peaks[i*peaks.size()/count];
            bin=std::max({bin,std::abs(v[0]),std::abs(v[1])});
        }
        error.clear();return true;
    }
};

// Stereo waveform-similarity overlap/add. The source clock sets duration,
// the independent read rate sets pitch. Both channels share the same splice.
// No stretching, matching or lookahead in the live guitar path.
class Player {
    std::unique_ptr<Track> current,retired;
    std::atomic<Track*> published{nullptr},reading{nullptr};
    std::uint64_t revision=0,loaded=0;
    double time=0,previous=0,next=0,lastStep=0;
    int hop=0,phase=0;
    bool prime=true;
    float gain=.35f;
    // Precompute a small bank of band-limited interpolators off the audio
    // thread. Upshifting and high-rate files need a lower cutoff to avoid
    // folding cymbals and other treble back into the audible range.
    static constexpr int taps=32,phases=64,cutoffs=32;
    using Kernel=std::array<float,taps>;
    std::vector<Kernel> kernels;
    int bank=0;
    Frame at(const Track& t,double x)const noexcept{
        if(x<0||x>=t.data.size())return {};
        const int center=int(x);
        if(lastStep==1.&&x==center)return t.data[center];
        const int start=center-taps/2+1;
        const auto& kernel=kernels[bank+int((x-center)*phases+.5)];
        Frame sum;
        const int end=std::min(taps,int(t.data.size())-start);
        for(int i=std::max(0,-start);i<end;++i){
            const auto v=t.data[start+i];sum.l+=v.l*kernel[i];sum.r+=v.r*kernel[i];
        }
        return sum;
    }
    double match(const Track& t,double expected,double step)const noexcept{
        // Fixed cost at all rates. Compare a decimated window on a coarse grid,
        // then refine the best lag to a source sample.
        const int radius=t.sr/100,stride=std::max(1,radius/64);
        const double span=hop*step;
        if(previous<0||expected<radius||std::max(previous,expected+radius)+span>=t.data.size())return expected;
        int offset=0;
        double best=-2;
        auto score=[&](int lag){
            double dot=0,energy=1.e-10;
            for(int j=0;j<64;++j){
                const double dx=span*j/64;
                auto a=t.data[size_t(previous+dx)],b=t.data[size_t(expected+lag+dx)];
                dot+=a.l*b.l+a.r*b.r;
                energy+=b.l*b.l+b.r*b.r;
            }
            const double value=dot/std::sqrt(energy);
            if(value>best||(value==best&&std::abs(lag)<std::abs(offset))){best=value;offset=lag;}
        };
        for(int lag=-radius;lag<=radius;lag+=stride)score(lag);
        int coarse=offset;
        for(int lag=std::max(-radius,coarse-stride);lag<=std::min(radius,coarse+stride);++lag)score(lag);
        return expected+offset;
    }
public:
    Player():kernels(cutoffs*(phases+1)){
        constexpr auto pi=ir::detail::pi;
        for(int c=1;c<=cutoffs;++c)for(int f=0;f<=phases;++f){
            auto& kernel=kernels[(c-1)*(phases+1)+f];
            double sum=0;
            for(int i=0;i<taps;++i){
                const double dx=i-taps/2+1-double(f)/phases;
                const double angle=pi*dx*c/cutoffs;
                const auto window=.5+.5*std::cos(2*pi*dx/taps);
                kernel[i]=float(window*(angle==0?1:std::sin(angle)/angle));
                sum+=kernel[i];
            }
            for(auto& k:kernel)k=float(k/sum);
        }
    }
    std::atomic<bool> playing{false},repeat{false};
    std::atomic<float> level{.35f},position{0},seek{-1};
    std::atomic<int> tempo{100},pitch{0};
    const Track* track()const{return current.get();} // message thread
    void collect(){
        if(retired&&reading.load()!=retired.get())retired.reset();
    }
    void load(std::unique_ptr<Track> t){
        if(t)t->revision=++revision;
        playing=false;
        published=t.get();
        auto used=reading.load();
        if(retired.get()!=used)retired.reset();
        if(current&&current.get()==used)retired=std::move(current);
        current=std::move(t);
        position=0;seek=0;
    }
    void prepare(int rate)noexcept{hop=std::max(1,rate/50);prime=true;playing=false;}
    bool mix(float* l,float* r,int n,int rate)noexcept{
        // One audio reader, immutable tracks. Deletion stays on the UI thread.
        auto* t=published.load();if(!t||rate<=0)return false;
        reading=t;
        if(published.load()!=t||t->data.empty()){reading=nullptr;return false;}
        if(t->revision!=loaded){loaded=t->revision;time=0;prime=true;}
        const double size=double(t->data.size());
        const float jump=seek.exchange(-1);
        if(jump>=0){time=std::min(1.f,jump)*size;prime=true;position=float(time/size);}
        if(!playing){reading=nullptr;return false;}
        const double ratio=double(t->sr)/rate;
        const double speed=ratio*tempo.load()*.01;
        const int shift=pitch.load();
        const double step=shift==0?ratio:ratio*std::exp2(shift/12.);
        if(step!=lastStep){
            prime=true;lastStep=step;
            bank=(std::clamp(int(cutoffs/step),1,cutoffs)-1)*(phases+1);
        }
        const float target=level.load();
        for(int i=0;i<n;++i){
            if(time>=size){time=0;prime=true;if(!repeat){playing=false;break;}}
            Frame y;
            if(std::abs(step-speed)<1.e-10){y=at(*t,time);prime=true;}
            else{
                if(prime){phase=0;next=previous=time;prime=false;}
                if(phase==hop){phase=0;previous=next;next=match(*t,time,step);}
                auto a=at(*t,previous),b=at(*t,next);
                float k=float(phase++)/hop;k=k*k*(3-2*k);
                y={a.l+(b.l-a.l)*k,a.r+(b.r-a.r)*k};
                previous+=step;next+=step;
            }
            gain+=.005f*(target-gain);
            l[i]+=gain*y.l;r[i]+=gain*y.r;
            time+=speed;
        }
        if(published.load()==t)position=float(std::min(1.,time/size));
        reading=nullptr;return true;
    }
};
}
