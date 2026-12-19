#include "../Source/MasterEq.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

// The process path, including the first analyzed block and concurrent changes,
// may not allocate on the test audio thread.
static thread_local bool audio=false;
void* operator new(std::size_t n){
    if(audio)std::abort();
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n){return ::operator new(n);}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void releaseMemory(void* p){std::free(p);}
void operator delete(void* p)noexcept{releaseMemory(p);}
void operator delete[](void* p)noexcept{releaseMemory(p);}
void operator delete(void* p,std::size_t)noexcept{releaseMemory(p);}
void operator delete[](void* p,std::size_t)noexcept{releaseMemory(p);}

namespace {
using Eq=rift::MasterEq;
using State=rift::MasterEqState;
using Audio=std::vector<float>;
using Spectrum=rift::MasterSpectrum;
#define CHECK(q) do{if(!(q)){std::fprintf(stderr,"Failure %d: %s\n",__LINE__,#q);std::abort();}}while(false)
struct Stream {
    std::vector<int> data;
    int pos=0;
    int getNumBytesRemaining()const{return (int(data.size())-pos)*4;}
    int readInt(){return data.at(pos++);}
    void writeInt(int n){data.push_back(n);}
    void writeFloat(float x){int n;std::memcpy(&n,&x,4);writeInt(n);}
    float readFloat(){int n=readInt();float v;std::memcpy(&v,&n,4);return v;}
};
constexpr int sr=48000;
constexpr double tau=6.283185307179586;
Audio wave(double hz,float peak,int rate=sr){
    Audio x(rate);for(int i=0;i<rate;++i)x[i]=float(peak*std::sin(tau*hz*i/rate));return x;
}
void process(Eq& eq,Audio& x,int block=137,Audio* y=nullptr,bool power=true){
    audio=true;
    for(int i=0;i<int(x.size());i+=block){
        eq.process(x.data()+i,y?y->data()+i:nullptr,std::min(block,int(x.size())-i),power);
    }
    audio=false;
    for(auto a:x)CHECK(std::isfinite(a));
}
double rms(const Audio& x){
    double p=0;int n=int(x.size());
    for(int i=n/2;i<n;i++)p+=double(x[i])*x[i];
    return std::sqrt(p/(n-n/2));
}
double gain(State s,double hz,float peak=.03f,int rate=sr){
    Eq eq;eq.prepare(rate);CHECK(eq.set(s));
    auto x=wave(hz,peak,rate);auto dry=rms(x);process(eq,x);
    return 20*std::log10(rms(x)/dry);
}
State program(){
    State s;s.enabled=s.compressor=true;s.low=210;s.high=3100;s.trim=-2;
    for(auto& b:s.bands){b.range=-5;b.threshold=-28;b.gain=1;}
    s.bands[3].shape=State::HighShelf;s.lanes[1].ratio=4.5f;s.lanes[0].active=false;
    return s;
}
void serialization(){
    Eq eq;CHECK(eq.set(program()));
    Stream stream;eq.write(stream);CHECK(stream.getNumBytesRemaining()==Eq::bytes);
    State b;CHECK(Eq::readPatch(&stream,b)&&stream.getNumBytesRemaining()==0);
    Eq restored;CHECK(restored.set(b));Stream actual;restored.write(actual);
    CHECK(actual.data==stream.data);
    for(int i=0;i<int(stream.data.size());++i){
        auto bad=stream;bad.pos=0;bad.data[i]=0x7fc00000;
        State previous=program();CHECK(!Eq::readPatch(&bad,previous)&&previous.enabled);
    }
    auto bad=stream;bad.pos=0;bad.data[8]=0x3fc00000;CHECK(!restored.restore(&bad));
    CHECK(!restored.snapshot().enabled);
    stream.pos=0;stream.data.pop_back();CHECK(!restored.restore(&stream));
    CHECK(!restored.restore(static_cast<Stream*>(nullptr)));
    auto malformed=program();malformed.bands[3].q=0;CHECK(!eq.set(malformed));CHECK(eq.snapshot().bands[3].q>0);
    malformed=program();malformed.lanes[1].ratio=INFINITY;CHECK(!eq.set(malformed));
    malformed=program();malformed.high=200;CHECK(!eq.set(malformed));
}
void bypass(){
    Eq eq;auto dry=wave(74,2),x=dry,y=wave(146,.2f),ref=y;
    process(eq,x,32,&y);CHECK(x==dry&&y==ref);
    auto s=program();CHECK(eq.set(s));
    process(eq,x,64,&y,false);CHECK(x==dry&&y==ref);
    auto low=wave(80,.2f);process(eq,low);CHECK(low[1]!=0);
    CHECK(eq.set({}));process(eq,low);
    x=dry;process(eq,x);CHECK(x==dry);
    State flat;flat.enabled=flat.compressor=true;
    for(auto& lane:flat.lanes)lane.ratio=1;
    eq.prepare(sr);CHECK(eq.set(flat));y=ref;process(eq,y);CHECK(y==ref);
    // The sample guard does not delay an impulse.
    Audio pulse(128);pulse[0]=4;process(eq,pulse);
    CHECK(pulse[0]>.94f&&pulse[0]<1&&pulse[1]==0);
}
void equalizer(){
    State s;s.enabled=true;
    auto& band=s.bands[2];band.frequency=1000;band.q=1.4f;
    double worst=0;
    for(auto shape:{State::Bell,State::LowShelf,State::HighShelf})
        for(float db:{-12.f,9.f})for(int rate:{44100,48000,96000}){
            band.shape=shape;band.gain=db;
            rift::eq_detail::Kernel k;k.design(float(rate),band.frequency,band.q,db,shape);
            for(double f:{75.,1000.,7000.}){
                const auto actual=gain(s,f,.02f,rate);
                const auto graph=10*std::log10(k.response(std::tan(tau*.5*f/rate)));
                worst=std::max(worst,std::abs(actual-graph));
                if(shape==State::Bell&&f==1000)CHECK(std::abs(actual-db)<.01);
                if(shape!=State::Bell&&f==1000)CHECK(std::abs(actual-.5*db)<.01);
            }
        }
    std::printf("54 transfer tests | largest graph mismatch %.6f dB\n",worst);CHECK(worst<.01);
    band.shape=State::Bell;band.frequency=800;band.q=3;
    band.gain=0;band.range=-9;band.threshold=-30;
    auto strong=gain(s,800,.3f),weak=gain(s,800,.003f),far=gain(s,8000,.3f);
    std::printf("Dynamic 800 Hz | hot %.3f dB, quiet %.3f dB, 8 kHz %.3f dB\n",strong,weak,far);
    CHECK(strong<-8.9&&std::abs(weak)<.01&&std::abs(far)<.02);
    band.range=6;CHECK(gain(s,800,.3f)>5.9);
    band.active=false;CHECK(std::abs(gain(s,800,.3f))<.001);
    band.active=true;band.range=-9;
    Eq eq;CHECK(eq.set(s));auto x=wave(800,.003f),y=wave(800,.3f);
    process(eq,x,64,&y);CHECK(eq.meter(2)<-8.9);CHECK(std::abs(rms(x)/rms(y)-.01)<.00001);
    Audio silence(sr*2);process(eq,silence);CHECK(std::abs(eq.meter(2))<.002);
}
void contours(){
    rift::EqInk ink;
    ink.start(.75f,0);ink.line(.56f,6);ink.line(.43f,0);ink.line(.15f,-6);
    auto c=ink.finish();CHECK(c.size>=4&&c.valid());
    CHECK(c.at(.13f)<0&&c.at(.57f)>5);
    State s;s.enabled=true;
    s.curves[0]=c;
    s.curves[1].size=3;
    s.curves[1].points={{{.41f,0},{.56f,-3},{.74f,0}}};
    for(int rate:{44100,48000,96000}){
        const auto f=20*std::pow(1000.,.56);
        auto fit=rift::eq_detail::ContourBank::fit(s,float(rate));
        rift::eq_detail::ContourBank::Grid grid{float(rate)};
        double db=0;
        for(int i=0;i<rift::eq_detail::ContourBank::n;++i)
            db+=10*std::log10(grid.design(i,fit[i]).response(std::tan(tau*.5*f/rate)));
        auto sum=gain(s,f,.02f,rate);
        std::printf("Draw %d Hz | two layers %.4f dB, graph %.4f dB\n",rate,sum,db);
        CHECK(std::abs(db-sum)<.01&&std::abs(sum-3)<.8);
        s.curves[1].active=false;
        CHECK(std::abs(gain(s,f,.02f,rate)-6)<1);
        s.curves[1].active=true;
    }
    s.bands[11].gain=-5;s.bands[11].frequency=7400;
    Eq e;CHECK(e.set(s));
    Stream a;e.write(a);State copy;CHECK(Eq::readPatch(&a,copy));
    CHECK(copy.curves[0].size==c.size&&copy.curves[1].points[1].db==-3&&copy.bands[11].gain==-5);
    auto x=wave(230,.2f),y=x;
    e.prepare(96000);process(e,x,17);
    Eq e2;e2.prepare(96000);CHECK(e2.set(copy));process(e2,y,512);CHECK(x==y);
    auto bad=s;bad.curves[0].points[0].x=1;CHECK(!e.set(bad));
    bad=s;bad.curves[0].size=20;CHECK(!e.set(bad));
    // The 0.17 record ends after band 6 and the three compressor lanes.
    e.set(program());Stream old;e.write(old);
    old.data.erase(old.data.begin()+2+5+54,old.data.begin()+2+5+108);
    old.data.resize(Eq::legacyBytes/4);old.data[1]=int(old.data.size())-2;
    old.writeInt(0x53434e31);
    CHECK(Eq::readPatch(&old,copy)&&old.readInt()==0x53434e31);
    CHECK(copy.bands[5].range==-5&&copy.bands[6].range==0&&copy.lanes[1].ratio==4.5f);
    CHECK(copy.placed[5]&&!copy.placed[6]&&copy.curves[0].size==0);
}
void multiband(){
    State s;s.enabled=s.compressor=true;
    for(auto& l:s.lanes){l.threshold=-32;l.ratio=5;l.active=false;}
    const float probe[]{50,700,11000};
    for(int i=0;i<3;i++){
        s.lanes[i].active=true;
        const double own=gain(s,probe[i],.35f),other=gain(s,probe[i==0?2:0],.35f);
        std::printf("Lane %d | %.0f Hz %.3f dB, outside %.3f dB\n",i+1,probe[i],own,other);
        CHECK(own<-5&&other>own+4);
        s.lanes[i].active=false;
    }
    s.lanes[0].active=true;
    Eq eq;CHECK(eq.set(s));auto x=wave(50,.4f),y=wave(50,-.04f);
    process(eq,x,137,&y);CHECK(eq.meter(6)<-10);CHECK(std::abs(rms(x)/rms(y)-10)<.001);
    s.compressor=false;CHECK(std::abs(gain(s,50,.2f))<.001);
}
void fft(){
    Eq eq;State s;s.enabled=true;
    auto& band=s.bands[1];band.frequency=1125;band.gain=-9;
    CHECK(eq.set(s));auto x=wave(1125,.5f),y=wave(1125,-.5f);
    Spectrum::Frame f;
    process(eq,x,137,&y);CHECK(!eq.spectrum.read(f));
    eq.spectrum.enable(true);x=wave(1125,.5f);y=wave(1125,-.5f);
    process(eq,x,137,&y);CHECK(eq.spectrum.read(f));CHECK(!eq.spectrum.read(f));
    auto peak=int(std::max_element(f.before.begin(),f.before.end())-f.before.begin());
    CHECK(peak==192);
    std::printf("Stereo anti-phase FFT | %.3f dBFS before, %.3f dBFS after\n",f.before[peak],f.after[peak]);
    CHECK(std::abs(f.before[peak]+6.0206)<.01&&std::abs(f.after[peak]+15.0206)<.01);
    eq.spectrum.enable(false);CHECK(!eq.spectrum.read(f));
    eq.spectrum.enable(true);Audio zero(Spectrum::size);process(eq,zero);CHECK(eq.spectrum.read(f));
    CHECK(f.before[peak]<-110);
    eq.prepare(96000);CHECK(!eq.spectrum.read(f));
}
void stress(){
    Eq eq;CHECK(eq.set(program()));
    auto a=wave(104,.5f),b=a;
    process(eq,a,32);eq.prepare(sr);process(eq,b,511);CHECK(a==b);
    for(int rate:{8000,44100,48000,96000,192000,384000}){
        eq.prepare(rate);
        Audio x(2048),y(2048);
        for(int i=0;i<32;++i){
            auto s=program();
            for(auto& band:s.bands){
                band.frequency=i%2?20:20000;band.q=i%2?10:.3f;
                band.shape=State::Shape(i%3);band.gain=i%2?18:-18;band.range=i%2?12:-12;
            }
            s.trim=i%3?12:-24;
            CHECK(eq.set(s));
            x=wave(80,2,2048);y=wave(201,4,2048);x[1]=NAN;y[4]=INFINITY;
            process(eq,x,17,&y);
            for(auto* channel:{&x,&y})for(auto v:*channel)CHECK(std::isfinite(v)&&std::abs(v)<1);
        }
    }
    std::atomic<bool> stop{false};
    eq.prepare(sr);eq.spectrum.enable(true);
    std::thread editor([&]{
        Spectrum::Frame f;
        int i=0;
        while(!stop){
            auto s=program();s.bands[0].frequency=20+(i++%1000);CHECK(eq.set(s));
            eq.spectrum.read(f);
        }
    });
    Audio x=wave(217,.4f),y=wave(112,.3f);
    process(eq,x,31,&y);
    stop=true;editor.join();
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<4;i++){x=wave(217,.4f);y=wave(112,.3f);process(eq,x,64,&y);}
    std::printf("4 s stereo with all dynamic bands and FFT capture | %.3f s\n",
               std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
}
}
int main(){serialization();bypass();equalizer();contours();multiband();fft();stress();std::puts("Master EQ tests passed");}
