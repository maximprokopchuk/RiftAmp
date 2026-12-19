#include "../Source/PedalRack.h"
#include "../Source/Tuner.h"
#include "../Source/SwitchFade.h"
#include "../Source/Diagnostics.h"
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace {
using namespace rift;
constexpr int block=64,rate=48000;
using Clock=std::chrono::steady_clock;
using Buffer=std::array<float,block>;
static std::uint64_t hash=14695981039346656037ull;
void update(const Buffer& b){
    for(auto x:b){
        std::uint32_t bits;
        std::memcpy(&bits,&x,4);
        hash=(hash^bits)*1099511628211ull;
    }
}
#define CHECK(q) do{if(!(q)){std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#q);std::abort();}}while(false)
void checkTransitions(){
    for(int sr:{8000,44100,48000,96000,192000,384000}){
        SwitchFade fade;fade.prepare(sr);
        const auto initial=preset(0);
        const auto n=int(std::lround(sr*.003));
        std::vector<float> l(n+3,-.25f),r(n+3,.5f);
        fade.finish(l.data(),r.data(),n+3,fade.epoch(),0,initial,0);
        for(int i=0;i<n+3;++i)CHECK(l[i]==-.25f&&r[i]==.5f);
        {
            SwitchFade::Edit edit(fade);
            CHECK(fade.editing());
        }
        CHECK(!fade.editing()&&fade.epoch()==1);
        std::fill(l.begin(),l.end(),.75f);std::fill(r.begin(),r.end(),-.5f);
        for(int pos=0;pos<n+3;pos+=31){
            fade.finish(l.data()+pos,r.data()+pos,std::min(31,n+3-pos),fade.epoch(),0,initial,0);
        }
        CHECK(l[0]==-.25f&&r[0]==.5f);
        for(int i=1;i<=n;++i){
            CHECK(l[i]>=l[i-1]&&r[i]<=r[i-1]);
            CHECK(l[i]-l[i-1]<1.51f/n);
        }
        CHECK(l[n]==.75f&&r[n]==-.5f);
        float mono=.5f;
        fade.finish(&mono,nullptr,1,1,1,initial,0);
        CHECK(mono==.75f);
        auto changed=initial;changed[channel]=0;mono=-.5f;
        fade.finish(&mono,nullptr,1,1,1,changed,0);
        CHECK(mono==.75f);
        fade.prepare(sr);mono=-.25f;
        fade.finish(&mono,nullptr,1,1,1,initial,0);
        CHECK(mono==-.25f);
    }
}
void checkLatency(){
    Diagnostics d;Diagnostics::Report report;
    d.prepare(48000);
    d.device(192,96);
    d.record(96,48,2,1,false,.2);
    CHECK(d.read(report)&&report.deviceMs()==6.&&report.budget()==2.);
    CHECK(report.ms(report.latency)==1.&&report.average==10.&&report.over==0);
    d.record(96,48,2,1,false,2.1);
    CHECK(d.read(report)&&report.peak==105.&&report.over==1&&report.blocks==2);
    d.reset();d.record(96,48,2,1,false,.5);
    CHECK(d.read(report)&&report.peak==25.&&report.over==0&&report.blocks==1);
    d.record(96,48,4,0,true,12.);
    CHECK(d.read(report)&&report.peak==600.&&report.over==0&&report.blocks==1);
    d.prepare(96000);
    CHECK(d.read(report)&&report.rate==96000&&report.blocks==0&&report.input==-1&&report.deviceMs()==0.);
}
void bench(const char* label,const PedalBoard& board){
    PedalRack rack;rack.prepare(rate);rack.set(board);
    Buffer input{},other{};
    for(int i=0;i<block;++i){input[i]=.08f*std::sin(.1f*i);other[i]=.12f*std::cos(.12f*i);}
    const auto start=Clock::now();
    for(int frames=0;frames<4*rate;frames+=block){
        auto l=input,r=other;
        rack.pre(l.data(),r.data(),block);
        rack.post(l.data(),r.data(),block);
        update(l);update(r);
    }
    const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::printf("%-18s %7.3f ms/s   fingerprint %016llx\n",label,ms/4,(unsigned long long)hash);
}
}
int main(){
    using namespace rift;
    checkLatency();checkTransitions();
    PedalBoard board;
    board.add(Pedal::Gate,false);board.add(Pedal::Compressor,false);board.add(Pedal::Razor,false);
    board.add(Pedal::Tape,true);board.add(Pedal::Hall,true);board.add(Pedal::Limiter,true);
    bench("Stereo rig",board);
    board={};
    for(int i=0;i<12;++i)board.add(Pedal::Type(i),i>=6);
    bench("Twelve pedals",board);
    for(int i=0;i<Pedal::types;++i){
        board={};board.add(Pedal::Type(i),i%2);bench(Pedal::models[i].name,board);
    }
    Tuner tuner;tuner.prepare(rate);tuner.enable(true);
    std::vector<float> input(rate);
    for(int i=0;i<rate;++i)input[i]=float(.1*std::sin(6.28318530718*82.41*i/rate));
    tuner.push(input.data(),nullptr,rate);
    auto start=Clock::now();double total=0;
    for(int i=0;i<180;++i){
        tuner.push(input.data()+i*128,nullptr,128);
        total+=tuner.read().hz;
    }
    const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::printf("Tuner 30 Hz UI   %7.3f ms/s   frequency %.3f Hz\n",ms/6,total/180);
    if(!std::isfinite(total)||std::abs(total/180-82.41)>.5)return 1;
}
