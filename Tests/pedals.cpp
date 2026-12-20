#include "../Source/PedalRack.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <thread>
#include <vector>

// Ordinary allocations on the test audio thread are a regression, including on
// the first block after replacing every slot. The concurrent writer may allocate.
static thread_local bool audioThread=false;
void* operator new(std::size_t n){
    if(audioThread)std::abort();
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n){return ::operator new(n);}
// Hide allocator details from GCC's incompatible-allocation heuristic.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void releaseMemory(void* p){std::free(p);}
void operator delete(void* p)noexcept{releaseMemory(p);}
void operator delete[](void* p)noexcept{releaseMemory(p);}
void operator delete(void* p,std::size_t)noexcept{releaseMemory(p);}
void operator delete[](void* p,std::size_t)noexcept{releaseMemory(p);}

namespace {
using P=rift::Pedal;
using B=rift::PedalBoard;
using Rack=rift::PedalRack;
using Audio=std::vector<float>;
constexpr int sr=48000;
constexpr double tau=6.283185307179586;
#define CHECK(q) do{if(!(q)){std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#q);std::abort();}}while(false)
struct Stream {
    std::vector<int> data;
    int pos=0;
    int getNumBytesRemaining(){return (int(data.size())-pos)*4;}
    int readInt(){return data.at(pos++);}
    void writeInt(int n){data.push_back(n);}
};
B one(P::Type type,bool post=false){B b;CHECK(b.add(type,post));return b;}
Audio wave(float freq=110,float level=.24f,int n=sr){
    Audio x(n);for(int i=0;i<n;++i)x[i]=level*std::sin(tau*freq*i/sr);return x;
}
void process(Rack& r,Audio& x,int block=137,Audio* right=nullptr,bool power=true){
    audioThread=true;
    for(int i=0;i<int(x.size());i+=block){
        int n=std::min(block,int(x.size())-i);
        auto* l=x.data()+i;auto* other=right?right->data()+i:nullptr;
        r.pre(l,other,n,power);
        r.post(l,other,n);
    }
    audioThread=false;
    for(float a:x)CHECK(std::isfinite(a)&&std::abs(a)<=16);
}
Audio render(const B& b,Audio x,float expression=1,int block=137){
    Rack r;CHECK(r.set(b));r.prepare(sr);r.setExpression(expression);
    process(r,x,block);return x;
}
double rms(const Audio& x,int start=0){
    double p=0;for(int i=start;i<int(x.size());i++)p+=x[i]*x[i];
    return std::sqrt(p/(x.size()-start));
}
double amplitude(const Audio& x,double f){
    double a=0,b=0;
    for(int i=sr/2;i<sr;++i){
        a+=x[i]*std::sin(tau*f*i/sr);
        b+=x[i]*std::cos(tau*f*i/sr);
    }
    return std::hypot(a,b)*4/sr;
}
void routing(){
    Rack r;r.prepare(sr);
    auto dry=wave(),x=dry,y=wave(93),original=y;
    process(r,x,64,&y);CHECK(x==dry&&y==original);
    B b=one(P::Moss);
    CHECK(b.add(P::Moss,true)&&b.add(P::Gate,false));
    CHECK(b.split==2&&b.slots[2].id!=b.slots[0].id);
    b.slots[2].adjust(0,81);CHECK(b.slots[0].value[0]==23);
    CHECK(!b.move(0,9,true)&&b.valid());
    CHECK(b.move(0,2,true)&&b.split==1&&b.slots[2].id==0&&b.slots[1].value[0]==81);
    CHECK(b.move(1,0,false)&&b.split==2&&b.slots[0].value[0]==81);
    CHECK(b.erase(1)&&b.count==2&&b.split==1);
    CHECK(r.set(b));
    process(r,x,64,&y,false);CHECK(x==dry&&y==original);
    B bypass=b;
    for(int i=0;i<bypass.count;++i)bypass.slots[i].enabled=false;
    CHECK(r.set(bypass));process(r,x,64,&y);CHECK(x==dry&&y==original);
    CHECK(r.set(b));
    r.pre(x.data(),nullptr,sr);
    CHECK(x!=dry);auto first=x;
    CHECK(r.set({}));
    r.post(x.data(),nullptr,sr);CHECK(x!=first); // Snapshot spans the rig.
    auto next=x;process(r,x);CHECK(x==next);
    CHECK(r.set(b));
    B invalid=b;invalid.slots[0].id=invalid.slots[1].id;
    CHECK(!r.set(invalid));invalid=b;invalid.slots[1].value[0]=NAN;
    CHECK(!r.set(invalid));invalid=b;invalid.split=8;CHECK(!r.set(invalid));
    Stream s;r.write(s);
    Rack restored;CHECK(restored.restore(&s));Stream again;restored.write(again);CHECK(again.data==s.data);
    CHECK(render(restored.board(),dry)==render(b,dry));
    auto spare=s;spare.pos=0;spare.data.back()=7;
    CHECK(!restored.restore(&spare));
    auto grid=s;grid.pos=0;grid.data[6]=11; // 1.1 percent on an integer knob
    CHECK(!restored.restore(&grid));
    auto copy=s;copy.pos=0;copy.data[3]=INT32_MAX;
    CHECK(!restored.restore(&copy)&&!restored.board().count);
    s.data.pop_back();s.pos=0;CHECK(!restored.restore(&s));
    CHECK(!restored.restore(static_cast<Stream*>(nullptr)));
    for(int i=0;i<10;++i)CHECK(b.add(P::Tape,i%2==0));
    CHECK(b.valid()&&!b.add(P::Moss,false));
}
void catalog(){
    Rack original,restored;
    // Frozen IDs, fixed 348-byte FX10 patch, legacy knobs in tenths.
    constexpr P::Type old[]{P::Moss,P::Amber,P::Razor,P::Gate,P::Compressor,P::Limiter,
        P::Whammy,P::Harmony,P::Octave,P::Shimmer,P::Hall,P::Plate,P::Tape};
    for(int i=0;i<13;++i)CHECK(old[i]==i);
    for(int t=0;t<P::types;++t){
        const auto type=P::Type(t);
        for(const auto& model:{P::make(type),P::starter(type)}){
            B b;CHECK(b.insert(model,0,false)&&b.valid()&&original.set(b));
            Stream s;original.write(s);
            CHECK(s.getNumBytesRemaining()==348&&s.data[0]==0x46583130&&s.data[3]==t);
            for(int j=0;j<4;++j){
                const int scale=(type>=P::Analog&&type<=P::Dimension&&j==0)?100:10;
                CHECK(s.data[6+j]==std::round(model.value[j]*scale));
            }
            CHECK(restored.restore(&s)&&s.getNumBytesRemaining()==0);
            CHECK(restored.board().slots[0].value==model.value);
        }
    }
    B full;
    for(int t=P::PingPong;t<=P::VCA;++t)CHECK(full.insert(P::starter(P::Type(t)),full.count,t>=P::Analog));
    CHECK(original.set(full));
    Stream s;original.write(s);CHECK(restored.restore(&s));
    original.prepare(sr);restored.prepare(sr);
    auto l=wave(),r=wave(93),a=l,b=r;
    process(original,l,53,&r);process(restored,a,512,&b);
    CHECK(l==a&&r==b);
    s.pos=0;s.data[3]=P::types;CHECK(!restored.restore(&s));
}
void delays(){
    Rack rack;rack.prepare(sr);
    B ping=one(P::PingPong);
    ping.slots[0].value={100,50,100,100};
    auto stereo=[&](const B& board){
        CHECK(rack.set(board,true));
        Audio l(sr),r(sr);l[0]=r[0]=1;
        process(rack,l,79,&r);return std::make_pair(l,r);
    };
    const int d=sr/10;
    auto [l,r]=stereo(ping);
    CHECK(l[d]==1&&r[d]==0&&l[d*2]==0&&r[d*2]==.5f&&l[d*3]==.25f);
    ping.slots[0].value[2]=0;
    auto centered=stereo(ping);CHECK(centered.first==centered.second);
    Audio impulse(sr);impulse[0]=1;
    auto mono=render(ping,impulse);CHECK(mono[d]==1&&mono[d*2]==.5f);
    // A loud phrase ducks the first repeat, without erasing the feedback tail.
    auto duck=one(P::Ducking);duck.slots[0].value={300,50,100,100};
    std::fill(impulse.begin()+2*d,impulse.begin()+3*d,.6f);
    auto under=render(duck,impulse);duck.slots[0].value[2]=0;
    auto over=render(duck,impulse);
    CHECK(under[3*d]<.01&&over[3*d]==1&&under[6*d]>.35&&over[6*d]==.5f);
    auto digital=one(P::Digital);digital.slots[0].value={1800,50,18000,100};
    // Maximum read distance, both sides of the extension boundary and wrap.
    for(int rate:{8000,44100,48000,96000,192000,384000}){
        rack.prepare(rate);CHECK(rack.set(digital,true));
        int t=rate*18/10;
        Audio left(2*t+64),right(left.size());left[0]=.5f;right[rate]=.25f;
        process(rack,left,151,&right);
        for(int i=0;i<t;++i)CHECK(left[i]==0&&right[i]==0);
        CHECK(left[t]>.1&&left[2*t]>.01&&right[t]==0&&right[t+rate]>.05);
    }
    auto pulse=Audio(sr);pulse[0]=1;
    digital.slots[0].value[0]=100;
    auto bright=render(digital,pulse);digital.slots[0].value[2]=1000;
    CHECK(render(digital,pulse)[d]<.25f*bright[d]);
}
void modulationAndCompression(){
    auto x=wave();
    for(auto type:{P::Analog,P::Tri,P::Dimension}){
        B b=one(type);auto& p=b.slots[0];
        p.value[3]=0;CHECK(render(b,x)==x);
        p.value[3]=100;p.value[1]=0;
        Audio impulse(sr);impulse[0]=.5f;
        const auto taps=render(b,impulse);
        const int ms=sr/1000;
        if(type==P::Analog)CHECK(taps[14*ms]>.05&&taps[14*ms+1]>.01);
        if(type==P::Tri)CHECK(taps[11*ms]>.1&&taps[16*ms]>.1&&taps[21*ms]>.1);
        if(type==P::Dimension)CHECK(taps[8*ms]>.2&&taps[15*ms]>.2);
        p.value[1]=68;p.value[0]=.36f;
        auto slow=render(b,x);p.value[0]=.37f;
        CHECK(slow!=render(b,x));
        Rack rack;rack.prepare(sr);CHECK(rack.set(b));
        auto a=x,r=x;process(rack,a,64,&r);CHECK(a!=r);
        if(type!=P::Analog){
            p.value[2]=0;CHECK(rack.set(b,true));
            a=r=x;process(rack,a,64,&r);CHECK(a==r);
        }
    }
    Audio dc(sr,.5f);
    auto vca=one(P::VCA);
    const float threshold=rift::lin(-18);
    auto v=render(vca,dc);
    CHECK(std::abs(v.back()-threshold*std::pow(.5f/threshold,1.f/3.f))<.001f);
    vca.slots[0].value[1]=1;CHECK(render(vca,dc)==dc);
    auto fet=one(P::FET);
    auto f=render(fet,dc);CHECK(f[0]>f.back()*2&&f.back()<.3f);
    fet.slots[0].value[2]=12;CHECK(render(fet,dc)[64]>f[64]);
    auto opto=one(P::Opto);
    auto o=render(opto,dc);CHECK(o[0]>o.back()&&o.back()<.45f);
    opto.slots[0].value[3]=0;CHECK(render(opto,dc)==dc);
}
void sound(){
    auto input=wave();
    for(int t=P::Flanger;t<P::types;++t){
        auto board=one(P::Type(t));
        CHECK(render(board,input)!=input);
        board.slots[0].value[3]=0;
        CHECK(render(board,input)==input);
    }
    auto ring=one(P::RingMod);ring.slots[0].value={164,0,100,100};
    auto bands=render(ring,input);
    CHECK(amplitude(bands,54)>.08&&amplitude(bands,274)>.08&&amplitude(bands,110)<.001);
    auto fuzz=one(P::OctaveFuzz);fuzz.slots[0].value[1]=100;
    CHECK(amplitude(render(fuzz,input),220)>.012);
    auto green=render(one(P::Moss),input),yellow=render(one(P::Amber),input),tight=render(one(P::Razor),input);
    CHECK(green!=yellow&&green!=tight&&yellow!=tight);
    CHECK(amplitude(yellow,220)>amplitude(green,220)+.002);
    CHECK(rms(render(one(P::Razor),wave(55)))<rms(render(one(P::Razor),wave(660)))*.65);
    CHECK(rms(render(one(P::Gate),wave(110,.0001f)))<1.e-6);
    CHECK(rms(render(one(P::Gate),input))>.16);
    auto openGate=one(P::Gate);openGate.slots[0].value[3]=0;
    CHECK(render(openGate,input)==input);
    Rack linked;linked.prepare(sr);CHECK(linked.set(one(P::Gate)));
    auto detector=input,quiet=wave(146,.0001f),original=quiet;
    process(linked,detector,137,&quiet);CHECK(rms(quiet,sr/2)>.98*rms(original,sr/2));
    CHECK(rms(render(one(P::Compressor),wave(110,.9f)),sr/2)<.39);
    auto loud=wave(110,3.f);
    auto post=one(P::Amber,true);post.slots[0].value[2]=18;
    auto guarded=render(post,loud);
    for(auto v:guarded)CHECK(std::abs(v)<1);
    post.slots[0].enabled=false;
    CHECK(render(post,loud)==loud&&render({},loud)==loud);
    auto max=render(one(P::Limiter),wave(110,1.8f));
    for(auto v:max)CHECK(std::abs(v)<.892f);
    CHECK(render(one(P::Whammy),input,0)==input);
    auto upper=render(one(P::Whammy),input),voices=render(one(P::Harmony),input),oct=render(one(P::Octave),input);
    std::printf("Whammy 220 Hz %.4f, Twin 164.81 %.4f / 82.41 %.4f, Octave 55 %.4f\n",
       amplitude(upper,220),amplitude(voices,164.81),amplitude(voices,82.41),amplitude(oct,55));
    CHECK(amplitude(upper,220)>.16&&amplitude(upper,110)<.03);
    CHECK(amplitude(voices,164.81)>.025&&amplitude(voices,82.41)>.012);
    CHECK(amplitude(oct,55)>.08&&amplitude(oct,220)>.01);
    Audio impulse(sr);impulse[0]=.5f;
    auto tape=one(P::Tape);tape.slots[0].value={200,50,0,100};
    Rack restored;restored.prepare(sr);CHECK(restored.set(tape));
    Stream serialized;restored.write(serialized);
    Audio pulse(128);pulse[0]=1;process(restored,pulse);
    CHECK(restored.restore(&serialized));Audio silent(sr);process(restored,silent);
    CHECK(rms(silent)==0);
    auto echo=render(tape,impulse);
    CHECK(echo[sr/5]>.2&&echo[2*sr/5]>.04&&echo[2*sr/5]<echo[sr/5]);
    for(int i=0;i<sr/5-1;++i)CHECK(echo[i]==0);
    auto hall=render(one(P::Hall),impulse),plate=render(one(P::Plate),impulse),shimmer=render(one(P::Shimmer),impulse);
    CHECK(hall!=plate&&plate!=shimmer&&shimmer!=hall);
    for(auto x:{&hall,&plate,&shimmer})CHECK(rms(*x,sr/3)>1.e-5&&rms(*x,1)<.05);
    B path=one(P::Razor);CHECK(path.add(P::Gate,false));path.slots[1].value[0]=-25;
    auto a=render(path,wave(330,.02f));CHECK(path.move(1,0,false));
    CHECK(rms(a)>rms(render(path,wave(330,.02f)))*2);
    // End state must not depend on host callback segmentation.
    for(int t=0;t<P::types;t++){
        B b=one(P::Type(t));
        CHECK(render(b,input,1,32)==render(b,input,1,511));
    }
}
void withEngine(){
    auto signal=wave(146.83f,.1f);
    auto renderRig=[&](B board){
        auto left=signal;Audio right(sr);
        rift::Engine e;e.prepare(sr);
        const auto params=rift::preset(0);
        Rack r;r.prepare(sr);CHECK(r.set(board));
        audioThread=true;
        for(int i=0;i<sr;i+=64){
            r.pre(left.data()+i,nullptr,64);
            e.process(left.data()+i,right.data()+i,64,params,true);
            r.post(left.data()+i,right.data()+i,64);
        }
        audioThread=false;
        for(int i=0;i<sr;++i)CHECK(std::isfinite(left[i])&&std::isfinite(right[i]));
        return left;
    };
    B b=one(P::Moss);CHECK(b.add(P::Tape,true));
    for(auto& slot:b.slots)slot.enabled=false;
    const auto reference=renderRig({});
    CHECK(reference==renderRig(b));
    b.slots[0].enabled=b.slots[1].enabled=true;
    CHECK(reference!=renderRig(b));
    auto pre=one(P::Razor);auto post=one(P::Razor,true);
    CHECK(renderRig(pre)!=renderRig(post));
}
void stress(){
    Rack r;
    for(int rate:{8000,44100,48000,96000,192000,384000}){
        r.prepare(rate);
        Audio x=wave(119,.3f,rate/10),y=wave(113,.1f,rate/10);
        for(int i=0;i<P::types;++i){
            auto board=one(P::Type(i),i%2);
            for(int j=0;j<4;++j){
                auto& slot=board.slots[0];
                auto d=slot.model().controls[j];slot.value[j]=i%2?d.hi:d.lo;
            }
            x[0]=NAN;y[2]=INFINITY;CHECK(r.set(board));process(r,x,37,&y);
            for(auto a:y)CHECK(std::isfinite(a)&&std::abs(a)<=16);
        }
    }
    r.prepare(sr);
    std::atomic<bool> stop{false};
    std::thread editor([&]{
        int i=0;
        while(!stop){
            B b;for(int j=0;j<5;++j)b.add(P::Type((i+j)%P::types),j>2);
            CHECK(r.set(b));i=(i+1)%P::types;
        }
    });
    Audio x=wave(80,.15f,2*sr);process(r,x,43);
    stop=true;editor.join();
    B full;for(int i=0;i<B::capacity;i++)full.add(P::Type(i),i>=6);
    CHECK(r.set(full));
    auto y=wave(91,.07f,2*sr);
    auto start=std::chrono::steady_clock::now();
    process(r,x,128,&y);
    std::printf("12 effects, 2 s stereo at 48 kHz: %.3f s\n",
           std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
}
}
int main(){
    routing();catalog();sound();delays();modulationAndCompression();withEngine();stress();
    std::puts("Pedal rack tests passed");
}
