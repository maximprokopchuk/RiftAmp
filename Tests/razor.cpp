#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace rift;

namespace {
using Block=std::vector<float>;
double energy(const Block& x,int sr,int from,int to){
    const int first=from*sr/1000,last=to*sr/1000;
    double sum=0;
    for(int i=first;i<last;i++)sum+=x[i]*x[i];
    return 10*std::log10(1.e-16+sum/(last-first));
}
struct Capture:ExternalPath {
    Capture(){hasModel=true;}
    float model(float x,int) noexcept override{return .8f*x;}
    float cabinetSignal(float x,int,float,float) noexcept override{return x;}
};
Block render(Block x,int sr,Head head,int block=64,bool strike=false,int ch=2,int rate=2,bool external=false){
    Engine e;e.prepare(sr);e.setModern(true);e.setHead(int(head));
    // Same cabinet, gate, gain and pedal chain on both heads.
    Capture model;
    if(external)e.setRoute({},&model,0.f);
    e.setStrike(strike);e.setQuality(rate);
    auto v=preset(8);
    v[channel]=float(ch);
    for(int i=0;i<int(x.size());i+=block){
        e.process(x.data()+i,nullptr,std::min(block,int(x.size())-i),v);
    }
    for(float a:x)assert(std::isfinite(a)&&std::abs(a)<.98f);
    return x;
}
}
int main(){
    static_assert(int(Head::Razor)==5 && presetHead(34)==5 && presetHead(35)==5);
    for(int sr:{44100,48000,96000}){
        Block riff(sr*420/1000),tap(sr/5),scrape(sr/5);
        // Five sixteenth notes at about 179 bpm, with low resonant tails.
        for(int i=0;i<int(riff.size());i++){
            const float t=std::fmod(float(i)/sr,.084f);
            const float a=2*pi*98*t;
            riff[i]=.06f*(std::sin(a)+.21f*std::sin(3*a)+.14f*std::sin(6*a))*std::exp(-17*t);
        }
        auto old=render(riff,sr,Head::Rift),dry=render(riff,sr,Head::Razor);
        assert(dry==render(riff,sr,Head::Razor,37));
        assert(dry==render(riff,sr,Head::Razor,512));
        auto contrast=[&](const Block& x,int ms){
            return energy(x,sr,ms+5,ms+27)-energy(x,sr,ms+62,ms+81);
        };
        for(int n=0;n<5;n++){
            const int pos=n*84;
            const auto a=contrast(old,pos),b=contrast(dry,pos);
            std::printf("%d Hz, hit %d, attack over decay %.2f / %.2f dB\n",sr,n+1,a,b);
            assert(b>a+3 && energy(dry,sr,pos+5,pos+27)>-24);
        }
        std::mt19937 rng(31);
        float previous=0;
        for(int i=0;i<int(tap.size());i++){
            const float t=float(i)/sr,a=2*pi*494*t;
            tap[i]=.004f*(std::sin(a)+.21f*std::sin(3*a)+.14f*std::sin(6*a))*std::exp(-1.75f*t);
            const float r=(int(rng()%65536)-32768)/32768.f;
            scrape[i]=.007f*(r-previous);previous=r;
        }
        auto sustain=[&](const Block& x,Head head){return energy(render(x,sr,head),sr,40,150);};
        const auto soft=sustain(tap,Head::Razor),noise=sustain(scrape,Head::Razor);
        assert(soft>sustain(tap,Head::Rift)-3 && noise<sustain(scrape,Head::Rift));
        assert(soft>noise+25);

        // A second voicing holds the body of the note without losing the
        // next attack. Neither the old selector nor a loaded NAM is affected.
        auto strike=[&](const Block& src,int n=64){
            return render(src,sr,Head::Razor,n,true);
        };
        auto dense=strike(riff);
        assert(dense!=dry&&dense==strike(riff,37)&&dense==strike(riff,512));
        assert(energy(strike(tap),sr,40,150)>energy(strike(scrape),sr,40,150)+25);
        for(int i=1;i<5;++i){
            const int pos=i*84;
            const auto body=contrast(dense,pos);
            std::printf("Strike %d / %d contrast %.2f dB\n",sr,i,body);
            assert(body>0 && body<contrast(dry,pos)-3);
        }
        for(int q:{1,2,4}){
            const auto a=render(riff,sr,Head::Razor,32,true,2,q);
            assert(a==render(riff,sr,Head::Razor,257,true,2,q)&&energy(a,sr,10,75)>-38);
        }
        for(int ch:{0,1})assert(render(tap,sr,Head::Razor,64,true,ch)==render(tap,sr,Head::Razor,64,false,ch));
        assert(render(tap,sr,Head::Forge,64,true)==render(tap,sr,Head::Forge));
        assert(render(riff,sr,Head::Razor,64,true,2,2,true)==render(riff,sr,Head::Razor,64,false,2,2,true));
        Engine e;e.prepare(sr);e.setHead(5);e.setModern(true);
        for(int i=0;i<80;i++){
            e.setStrike(i%2==0);e.setQuality(1<<(i%3));
            e.process(riff.data()+i*64,nullptr,64,preset(34));
        }
        for(float x:riff)assert(std::isfinite(x)&&std::abs(x)<.98f);
    }
}
