#pragma once
#include "EqContour.h"
#include <atomic>
#include <complex>
#include <cstdint>
#include <memory>
#include <mutex>

namespace rift {

struct MasterEqState {
    enum Shape { Bell, LowShelf, HighShelf };
    struct Band {
        float frequency=1000,gain=0,q=1,threshold=-30,range=0,attack=12,release=180;
        Shape shape=Bell;
        bool active=true;
    };
    struct Lane {
        float threshold=-24,ratio=2.5f,attack=18,release=160,makeup=0;
        bool active=true;
    };
    bool enabled=false,compressor=false;
    float trim=0,low=160,high=2400;
    static constexpr int bandCount=12,curveCount=4;
    // Preserve the six original slots and their order for 0.17 sessions.
    std::array<bool,bandCount> placed{};
    std::array<EqContour,curveCount> curves{};
    bool visible(int i)const{return placed[i]||bands[i].gain!=0||bands[i].range!=0;}
    std::array<Band,bandCount> bands{{
        {70,0,.7f,-30,0,20,240,LowShelf},
        {165,0,1.1f},{420,0,1.2f},{1200,0,1.3f},{3500,0,1.6f},
        {8400,0,.7f,-30,0,6,130,HighShelf}
    }};
    std::array<Lane,3> lanes{{{-26,2.4f,30,210},{-24,2,16,150},{-26,2,6,100}}};
    bool valid()const noexcept{
        auto within=[](float v,float lo,float hi){return v>=lo&&v<=hi;};
        auto common=[&](auto& b){
            return within(b.threshold,-72,0)&&within(b.attack,.5f,200)&&within(b.release,15,1500);
        };
        if(!within(trim,-24,12)||!within(low,40,600)||!within(high,800,10000))return false;
        for(auto& c:curves)if(!c.valid())return false;
        for(auto& b:bands)
            if(!common(b)||!within(b.frequency,20,20000)||!within(b.gain,-18,18)||
               !within(b.q,.3f,10)||!within(b.range,-12,12)||
               b.shape<Bell||b.shape>HighShelf)return false;
        for(auto& b:lanes)
            if(!common(b)||!within(b.ratio,1,20)||!within(b.makeup,-12,12))return false;
        return true;
    }
};

// Audio publishes stereo input and output only while the graph is live. Both
// channels are retained so opposite-polarity stereo content remains visible.
// The Hann window, two packed stereo transforms and display smoothing run on
// the editor thread, never the audio callback.
class MasterSpectrum {
public:
    static constexpr int size=8192,bins=size/2+1;
    struct Frame {
        std::array<float,bins> before{},after{};
        float rate=48000;
        std::uint32_t cursor=0,epoch=0;
    };
private:
    struct Pair {float l,r;};
    using Cell=std::atomic<Pair>;
    static_assert(Cell::is_always_lock_free);
    static constexpr int capacity=size*2;
    struct History {
        std::array<Cell,capacity> before{},after{};
    };
    std::unique_ptr<History> history{new History};
    std::atomic<std::uint32_t> request{0},session{0},written{0};
    std::atomic<float> sampleRate{48000};
    std::uint32_t counter=0,writer=0;
    static void transform(const std::array<Cell,capacity>& ring,std::array<float,bins>& db,std::uint32_t end){
        std::array<std::complex<float>,size> data;
        for(int i=0,j=0;i<size;++i){
            auto pair=ring[(end-size+i)&(capacity-1)].load(std::memory_order_relaxed);
            const float win=.5f-.5f*std::cos((2*pi/size)*i);
            data[j]={pair.l*win,pair.r*win};
            int bit=size/2;
            for(;j&bit;bit>>=1)j^=bit;
            j|=bit;
        }
        for(int len=2;len<=size;len*=2){
            for(int j=0;j<len/2;++j){
                const auto twiddle=std::polar(1.f,-2*pi*j/len);
                for(int i=j;i<size;i+=len){
                    const auto odd=twiddle*data[i+len/2];
                    data[i+len/2]=data[i]-odd;
                    data[i]+=odd;
                }
            }
        }
        for(int i=0;i<bins;++i){
            // Parseval for the packed left+j*right transform. A bin-centred
            // full-scale sine in both channels reads 0 dBFS.
            float power=(std::norm(data[i])+std::norm(data[(size-i)%size]))*(4.f/(size*size));
            if(!i||i==size/2)power*=.25f;
            db[i]=10*std::log10(std::max(1.e-12f,power));
        }
    }
public:
    void enable(bool on)noexcept{
        auto old=request.load();
        if(bool(old&1)!=on)request.store(old+1);
    }
    void prepare(float rate)noexcept{
        sampleRate.store(rate);
        request.fetch_add(2);written=0;session=0;counter=0;
    }
    bool begin()noexcept{
        const auto token=request.load(std::memory_order_relaxed);
        if(!(token&1))return false;
        if(token!=writer){
            writer=token;counter=0;written=0;session=token;
        }
        return true;
    }
    void push(float l,float r,float a,float b)noexcept{
        auto i=counter++&(capacity-1);
        history->before[i].store(Pair{l,r},std::memory_order_relaxed);
        history->after[i].store(Pair{a,b},std::memory_order_relaxed);
    }
    void finish()noexcept{written.store(counter,std::memory_order_release);}
    bool read(Frame& frame)const{
        auto key=session.load(),end=written.load(std::memory_order_acquire);
        if(key!=request.load()||!(key&1)||end<size||(key==frame.epoch&&end==frame.cursor))return false;
        Frame candidate;
        candidate.epoch=key;candidate.cursor=end;candidate.rate=sampleRate.load();
        transform(history->before,candidate.before,end);
        transform(history->after,candidate.after,end);
        if(key!=session.load()||written.load()-end>capacity-size)return false;
        frame=candidate;return true;
    }
};

namespace eq_detail {
using State=MasterEqState;
// Topology-preserving state variable filters. Their two integrator states are
// independent of Q, frequency and gain, so the controls can move during playback.
struct Kernel {
    double g=0,k=1,a1=0,a2=0,a3=0,m0=1,m1=0,m2=0;
    void design(float sr,float hz,float q,float db,State::Shape shape,bool detector=false){
        const double a=std::exp2(double(db)/12.04119982656);
        g=std::tan(3.141592653589793*std::min(.465,double(hz)/sr));
        k=1./q;
        m0=1;m1=m2=0;
        if(detector){
            if(shape==State::Bell){m0=0;m1=k;}
            else if(shape==State::LowShelf){m0=0;m2=1;}
            else {m1=-k;m2=-1;}
        }else if(shape==State::Bell){
            k/=a;m1=k*(a*a-1);
        }else if(shape==State::LowShelf){
            g/=std::sqrt(a);m1=k*(a-1);m2=a*a-1;
        }else{
            g*=std::sqrt(a);m0=a*a;m1=k*(1-a)*a;m2=1-a*a;
        }
        a1=1/(1+g*(g+k));a2=g*a1;a3=g*a2;
    }
    double response(double w)const{
        const double u=w/g,t=1-u*u;
        const double r=m0*t+m2,i=(m0*k+m1)*u;
        return (r*r+i*i)/(t*t+k*k*u*u);
    }
};
struct Filter {
    double first=0,second=0;
    float tick(float x,const Kernel& c){
        const double v3=x-second,v1=c.a1*first+c.a2*v3,v2=second+c.a2*first+c.a3*v3;
        first=2*v1-first;second=2*v2-second;
        return float(c.m0*x+c.m1*v1+c.m2*v2);
    }
};
// The editor fits the sum of all strokes to a single bank of minimum-phase
// filters. No FFT buffering or solver on the audio thread. The white response
// uses these actual kernels, not the idealised control points.
struct ContourBank {
    static constexpr int n=41;
    using Gains=std::array<float,n>;
    struct Grid {
        float hz[n],q[n],rate;
        double w[n];
        explicit Grid(float sr):rate(sr){
            const auto ratio=std::pow(std::min(1000.f,.455f*sr/20),1.f/(n-1));
            const double step=std::log(ratio);
            for(int j=0;j<n;++j){
                hz[j]=20*std::pow(ratio,float(j));
                const double x=pi*hz[j]/sr;
                w[j]=std::tan(x);
                q[j]=float(std::max(.45,std::sin(2*x)/(3.8*x*step)));
            }
        }
        Kernel design(int j,float db)const{
            Kernel k;k.design(rate,hz[j],q[j],db,State::Bell);return k;
        }
    };
    static Gains fit(const State& s,float rate){
        Gains out{},error{};
        bool any=false;
        for(auto& c:s.curves)any|=c.size&&c.active&&c.amount>0;
        if(!any)return out;
        Grid grid(rate);
        for(int i=0;i<n;++i){
            const auto x=std::log10(grid.hz[i]/20)/3;
            for(auto& c:s.curves)if(c.active)error[i]+=c.at(x);
            error[i]=std::clamp(error[i],-36.f,18.f);
        }
        // Coordinate descent in dB. Bound both the combined target above
        // and each correction so contradictory, narrow strokes stay stable.
        for(int pass=0;pass<9;++pass)for(int k=0;k<n;++k){
            const int j=pass%2?n-1-k:k;
            const float next=std::clamp(out[j]+error[j],-24.f,18.f);
            if(std::abs(next-out[j])<.001f)continue;
            const auto prev=grid.design(j,out[j]),now=grid.design(j,next);
            for(int i=0;i<n;++i)
                error[i]-=float(10*std::log10(now.response(grid.w[i])/prev.response(grid.w[i])));
            out[j]=next;
        }
        return out;
    }
    Grid grid{48000};
    Gains target{},current{};
    struct Section {Kernel kernel;Filter channel[2];};
    std::array<Section,n> sections{};
    std::array<int,n> used{};
    int count=0;
    bool settling=false;
    void update(bool start,float speed){
        if(!settling&&!start)return;
        if(start)sections={};
        count=0;settling=false;
        for(int j=0;j<n;++j){
            auto& g=current[j];const auto goal=target[j];
            g=start?goal:mix(g,goal,speed);
            if(std::abs(g-goal)<.0002f)g=goal;else settling=true;
            if(!g){sections[j]={};continue;}
            sections[j].kernel=grid.design(j,g);used[count++]=j;
        }
    }
    void tick(float& l,float& r){
        for(int i=0;i<count;++i){
            auto& s=sections[used[i]];
            l=s.channel[0].tick(l,s.kernel);r=s.channel[1].tick(r,s.kernel);
        }
    }
};
struct Envelope {
    float power=0,db=0;
    void detect(float l,float r,float speed){
        power=mix(power,std::max(l*l,r*r),speed);
    }
    float over(float threshold)const{return 10*std::log10(std::max(power,1.e-12f))-threshold;}
    template<class Settings>void target(float reduction,const Settings& b,float delta){
        const float ms=std::abs(reduction)>std::abs(db)?b.attack:b.release;
        db=mix(db,reduction,1-std::exp(-delta/ms));
    }
};
struct Band {
    Kernel eq,side;
    Filter filter[2],sensor[2];
    Envelope envelope;
    float hz=1000,q=1,level=0;
    State::Shape shape=State::Bell;
    bool sensing=false;
};
// Two complementary TPT splits. The residual is formed by subtraction, so
// equal band gains sum to an undelayed dry sample at any crossover setting.
struct Split {
    float z=0;
    float lp(float x,float k){
        const float v=(x-z)*k;
        const float y=z+v;z=y+v;return y;
    }
};
struct Lane {
    Envelope envelope;
    float gain=1,target=1;
};
}

class MasterEq {
    using State=MasterEqState;
    static constexpr int previous=5+9*6+6*3,magic=0x45513231;
    static constexpr int count=5+10*State::bandCount+6*3+State::curveCount*(3+2*EqContour::capacity);
    using Bank=eq_detail::ContourBank;
    Bank contour;
    std::array<std::atomic<float>,Bank::n> contourWire{};
    static constexpr int step=16;
    using Words=std::array<float,count>;
    static_assert(std::atomic<int>::is_always_lock_free&&std::atomic<float>::is_always_lock_free);
    // Only non-audio clients serialize writes. The audio thread attempts
    // one coherent read per block and retains its previous snapshot on a race.
    mutable std::mutex guard;
    State saved{},target{};
    std::array<std::atomic<float>,count> wire{};
    std::atomic<int> serial{0};
    int seen=-1;
    std::atomic<float> rate{48000};
    std::array<std::atomic<float>,State::bandCount+3> meters{};
    std::array<eq_detail::Band,State::bandCount> bands{};
    std::array<eq_detail::Lane,3> lanes{};
    eq_detail::Split split[2][2];
    float sr=48000,delta=0,slide=0,envSpeed=0,gainSpeed=0,fadeStep=0;
    float gain=1,trim=1,cut[2]{},wet=0;
    int clock=0;
    bool running=false,started=false;
    static Words encode(const State& b){
        Words w{};int i=0;
        auto put=[&](float v){w[i++]=v;};
        put(b.enabled);put(b.compressor);put(b.trim);put(b.low);put(b.high);
        for(auto& e:b.bands){
            put(e.active);put(e.shape);put(e.frequency);put(e.gain);put(e.q);
            put(e.threshold);put(e.range);put(e.attack);put(e.release);
        }
        for(auto& e:b.lanes){
            put(e.active);put(e.threshold);put(e.ratio);put(e.attack);put(e.release);put(e.makeup);
        }
        for(bool used:b.placed)put(used);
        for(auto& c:b.curves){
            put(float(c.size));put(c.active);put(c.amount);
            for(auto& p:c.points){put(p.x);put(p.db);}
        }
        return w;
    }
    static bool decode(const Words& w,State& b,bool legacy=false){
        int i=0;bool ok=true;
        auto get=[&](){return w[i++];};
        auto flag=[&](){const float v=get();if(v!=0&&v!=1)ok=false;return v==1;};
        b.enabled=flag();b.compressor=flag();b.trim=get();b.low=get();b.high=get();
        for(int j=0;j<(legacy?6:State::bandCount);++j){
            auto& e=b.bands[j];
            e.active=flag();
            const auto shape=get();
            if(shape!=0&&shape!=1&&shape!=2)return false;
            e.shape=State::Shape(int(shape));
            e.frequency=get();e.gain=get();e.q=get();e.threshold=get();e.range=get();e.attack=get();e.release=get();
        }
        for(auto& e:b.lanes){
            e.active=flag();e.threshold=get();e.ratio=get();e.attack=get();e.release=get();e.makeup=get();
        }
        if(legacy){
            for(int j=0;j<6;++j)b.placed[j]=true;
        }else{
            for(auto& used:b.placed)used=flag();
            for(auto& c:b.curves){
                const float n=get();
                if(!(n>=0&&n<=EqContour::capacity)||n!=std::floor(n))return false;
                c.size=int(n);c.active=flag();c.amount=get();
                for(auto& p:c.points){p.x=get();p.db=get();}
            }
        }
        return ok&&b.valid();
    }
    void refresh(){
        const int version=serial.load();
        if(version==seen||(version&1))return;
        Words w{};
        for(int i=0;i<count;++i)w[i]=wire[i].load();
        Bank::Gains next{};
        for(int j=0;j<Bank::n;++j)next[j]=contourWire[j].load();
        State b;
        if(serial.load()!=version||!decode(w,b))return;
        if(contour.target!=next){contour.target=next;contour.settling=true;}
        target=b;seen=version;
    }
    void silence(){
        for(auto& m:meters)m.store(0,std::memory_order_relaxed);
        running=false;wet=0;
    }
    void configure(bool start){
        contour.update(start,slide);
        for(int i=0;i<State::bandCount;++i){
            auto& stage=bands[i];auto& b=target.bands[i];
            const float speed=start?1:slide;
            stage.hz=mix(stage.hz,b.frequency,speed);
            stage.q=mix(stage.q,b.q,speed);
            // Change shape at unity to avoid a sudden change in transfer.
            if(start||(stage.shape!=b.shape&&std::abs(stage.level)<.03f)){
                stage.shape=b.shape;stage.envelope={};
                stage.sensor[0]=stage.sensor[1]={};
            }
            const bool sensing=b.active&&b.range!=0;
            if(sensing!=stage.sensing){
                stage.sensor[0]=stage.sensor[1]={};
                stage.envelope.power=0;
            }
            stage.sensing=sensing;
            float t=std::clamp(stage.envelope.over(b.threshold)/12.f,0.f,1.f);
            stage.envelope.target(stage.sensing?b.range*t*t*(3-2*t):0,b,delta);
            float desired=b.active&&stage.shape==b.shape?b.gain+stage.envelope.db:0;
            stage.level=mix(stage.level,desired,speed);
            if(std::abs(stage.level-desired)<.0001f)stage.level=desired;
            stage.eq.design(sr,stage.hz,stage.q,stage.level,stage.shape);
            if(stage.sensing)stage.side.design(sr,stage.hz,stage.q,0,stage.shape,true);
        }
        for(int i=0;i<2;++i){
            float g=std::tan(pi*std::min(.45f,(i?target.high:target.low)/sr));
            cut[i]=mix(cut[i],g/(1+g),start?1.f:slide);
        }
        for(int i=0;i<3;i++){
            auto& lane=lanes[i];auto& b=target.lanes[i];
            const float over=lane.envelope.over(b.threshold);
            const float soft=over<=-3?0:over>=3?over:(over+3)*(over+3)/12;
            const bool active=target.compressor&&b.active;
            lane.envelope.target(active?-std::min(36.f,soft*(1-1/b.ratio)):0,b,delta);
            lane.target=active?lin(b.makeup+lane.envelope.db):1;
            if(start)lane.gain=lane.target;
        }
        trim=lin(target.trim);if(start)gain=trim;
    }
    void begin(bool instant){
        bands={};lanes={};for(auto& channel:split)for(auto& s:channel)s={};
        configure(true);clock=step;running=true;wet=instant?1:0;
    }
    void tick(float& l,float& r){
        if(!clock){configure(false);clock=step;}--clock;
        const float a=l,b=r;
        for(auto& stage:bands){
            if(stage.sensing){
                const auto x=stage.sensor[0].tick(a,stage.side),y=stage.sensor[1].tick(b,stage.side);
                stage.envelope.detect(x,y,envSpeed);
            }
            l=stage.filter[0].tick(l,stage.eq);r=stage.filter[1].tick(r,stage.eq);
        }
        contour.tick(l,r);
        const float lowL=split[0][0].lp(l,cut[0]),lowR=split[1][0].lp(r,cut[0]);
        const float midL=split[0][1].lp(l-lowL,cut[1]),midR=split[1][1].lp(r-lowR,cut[1]);
        const float x[]={lowL,midL,l-lowL-midL},y[]={lowR,midR,r-lowR-midR};
        for(int i=0;i<3;++i){
            auto& lane=lanes[i];lane.envelope.detect(x[i],y[i],envSpeed);
            lane.gain=mix(lane.gain,lane.target,gainSpeed);
            if(std::abs(lane.gain-lane.target)<.00002f)lane.gain=lane.target;
            l+=x[i]*(lane.gain-1);r+=y[i]*(lane.gain-1);
        }
        gain=mix(gain,trim,gainSpeed);
        if(std::abs(gain-trim)<.00002f)gain=trim;
        auto protect=[](float v){
            float z=std::abs(v);
            return z<=.94f?v:std::copysign(.94f+.055f*sat((z-.94f)/.055f),v);
        };
        l=mix(a,protect(l*gain),wet);r=mix(b,protect(r*gain),wet);
        wet=std::clamp(wet+(target.enabled?fadeStep:-fadeStep),0.f,1.f);
        if(!wet&&!target.enabled)silence();
    }
public:
    static constexpr int bytes=8+4*count,legacyBytes=8+4*previous;
    // 0..5 and 6..8 are the legacy band and compressor meters.
    static constexpr int bandMeter(int i){return i<6?i:i+3;}
    MasterSpectrum spectrum;
    MasterEq(){set({});prepare(48000);}
    int revision()const noexcept{return serial.load();}
    float sampleRate()const noexcept{return rate.load();}
    float meter(int i)const noexcept{return i>=0&&i<State::bandCount+3?meters[i].load(std::memory_order_relaxed):0;}
    State snapshot()const{std::lock_guard<std::mutex> lock(guard);return saved;}
    bool set(const State& b){
        if(!b.valid())return false;
        auto w=encode(b);
        std::lock_guard<std::mutex> lock(guard);
        const auto gains=Bank::fit(b,rate.load());
        serial.fetch_add(1);saved=b;
        for(int j=0;j<Bank::n;++j)contourWire[j]=gains[j];
        for(int i=0;i<count;++i)wire[i]=w[i];
        serial.fetch_add(1);return true;
    }
    template<class Stream>void write(Stream& out)const{
        out.writeInt(magic);out.writeInt(count);
        for(auto v:encode(snapshot()))out.writeFloat(v);
    }
    template<class Stream>static bool readPatch(Stream* in,State& result){
        if(!in||in->getNumBytesRemaining()<8||in->readInt()!=magic)return false;
        const int length=in->readInt();
        if((length!=count&&length!=previous)||in->getNumBytesRemaining()<4*length)return false;
        Words w{};
        for(int j=0;j<length;++j)w[j]=in->readFloat();
        State b;if(!decode(w,b,length==previous))return false;
        result=b;return true;
    }
    template<class Stream>bool restore(Stream* in){
        State b;bool ok=readPatch(in,b);set(b);return ok;
    }
    void prepare(double hz)noexcept{
        sr=std::isfinite(hz)?std::clamp(float(hz),8000.f,384000.f):48000.f;
        if(rate.load()!=sr){
            std::lock_guard<std::mutex> lock(guard);
            rate=sr;
            const auto gains=Bank::fit(saved,sr);
            serial.fetch_add(1);
            for(int j=0;j<Bank::n;++j)contourWire[j]=gains[j];
            serial.fetch_add(1);
        }
        contour.grid=Bank::Grid(sr);
        delta=1000*step/sr;slide=1-std::exp(-delta/8);
        envSpeed=1-std::exp(-1/(sr*.004f));gainSpeed=1-std::exp(-1/(sr*.002f));
        fadeStep=1/(.005f*sr);seen=-1;started=false;silence();spectrum.prepare(sr);
    }
    void process(float* left,float* right,int n,bool enabled)noexcept{
        if(!left||n<=0)return;
        refresh();
        if(!enabled&&running)silence();
        if(enabled&&target.enabled&&!running)begin(!started);
        started=true;
        const bool capture=spectrum.begin();
        if(!running&&!capture)return;
        auto safe=[](float v){return std::isfinite(v)?std::clamp(v,-16.f,16.f):0.f;};
        for(int i=0;i<n;++i){
            const float a=safe(left[i]),b=right?safe(right[i]):a;
            float l=a,r=b;
            if(running){
                tick(l,r);left[i]=l;if(right)right[i]=r;
            }
            if(capture)spectrum.push(a,b,l,r);
        }
        if(capture)spectrum.finish();
        if(running){
            for(int i=0;i<State::bandCount;++i)meters[bandMeter(i)].store(bands[i].envelope.db,std::memory_order_relaxed);
            for(int i=0;i<3;++i)meters[6+i].store(lanes[i].envelope.db,std::memory_order_relaxed);
        }
    }
};
}
