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
Block render(Block x,int sr,Head head,int block=64){
    Engine e;e.prepare(sr);e.setModern(true);e.setHead(int(head));
    // Same cabinet, gate, gain and pedal chain on both heads.
    auto v=preset(8);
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
    }
}
