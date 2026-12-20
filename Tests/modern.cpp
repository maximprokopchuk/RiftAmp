#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>
#include <random>

namespace {
using namespace rift;
using Audio=std::vector<float>;
struct Capture final : ExternalPath {
    Capture(){hasModel=true;}
    float model(float x,int)noexcept override{return .8f*x;}
    float cabinetSignal(float x,int,float,float)noexcept override{return x;}
};

Audio render(int sr,Audio x,bool modern,int ch=2,int block=64,bool nam=false,int head=0){
    Engine engine;
    Capture capture;
    engine.prepare(sr);engine.setModern(modern);engine.setHead(head);
    if(nam)engine.setRoute({},&capture,.5f);
    auto v=preset(0);
    v[channel]=float(ch);
    for(int i=0;i<int(x.size());i+=block){
        engine.process(x.data()+i,nullptr,std::min(block,int(x.size())-i),v);
    }
    for(float sample:x)assert(std::isfinite(sample)&&std::abs(sample)<=1);
    return x;
}
double rmsDb(const Audio& x,int sr,int from,int to){
    const int first=sr*from/1000,last=sr*to/1000;
    double sum=0;
    for(int i=first;i<last;i++)sum+=x[i]*x[i];
    return 10*std::log10(1.e-16+sum/(last-first));
}
Audio note(int sr,float hz,float volume,float decay){
    Audio input(sr/5);
    for(int i=0;i<int(input.size());i++){
        const float t=float(i)/sr,w=2*pi*hz*t;
        input[i]=volume*std::exp(-decay*t)*(std::sin(w)+.26f*std::sin(3*w)+.16f*std::sin(5*w));
    }
    return input;
}
}
int main(){
    for(int sr:{32000,44100,48000,96000,192000}){
        const auto input=note(sr,73,.06f,19);
        for(int ch:{0,1})assert(render(sr,input,true,ch)==render(sr,input,false,ch));
        assert(render(sr,input,true,2,64,true)==render(sr,input,false,2,64,true));
        for(int head=0;head<headCount;head++){
            auto a=render(sr,input,true,2,64,false,head);
            assert((a==render(sr,input,false,2,64,false,head))==singleChannel(head));
            assert(a==render(sr,input,true,2,512,false,head));
            if(head==0)assert(a==render(sr,input,true,2,37));
        }
        for(float hz:{55.f,73.f,98.f,110.f}){
            const auto low=note(sr,hz,.06f,19);
            auto attack=[&](bool modern){
                const auto x=render(sr,low,modern);
                return rmsDb(x,sr,3,33)-rmsDb(x,sr,70,100);
            };
            const auto a=attack(false),b=attack(true);
            // Very low fundamentals used to be attenuated as noise. They
            // should keep a full hit and still decay before the next note.
            assert(b>4.5&&b<12);
            if(hz>=98)assert(b>a+1);
            std::printf("%d Hz / %.0f Hz note, attack over decay %.2f -> %.2f dB\n",sr,hz,a,b);
        }
        Engine switched;switched.prepare(sr);
        auto v=preset(0);
        auto both=input;
        switched.process(both.data(),nullptr,256,v);
        auto classic=switched;
        switched.setModern(true);
        float first=input[256],reference=first;
        switched.process(&first,nullptr,1,v);classic.process(&reference,nullptr,1,v);
        assert(std::abs(first-reference)<.001f);
        for(int i=0;i<8;i++){
            switched.setModern(i%2==0);
            both=input;
            switched.process(both.data(),nullptr,113,v);
            for(float x:both)assert(std::isfinite(x)&&std::abs(x)<=1);
        }
        const auto tap=note(sr,494,.004f,4);
        Audio hiss(sr/5);
        std::mt19937 rng(31);
        float previous=0;
        for(float& x:hiss){
            const float sample=(int(rng()%65536)-32768)/32768.f;
            x=.007f*(sample-previous);previous=sample;
        }
        auto strength=[&](Audio x,bool modern){return rmsDb(render(sr,x,modern),sr,40,150);};
        const auto a=strength(tap,false),b=strength(tap,true);
        const auto h=strength(hiss,false),k=strength(hiss,true);
        assert(b>a && k<h && b>k+20);
        std::printf("Tap %.2f -> %.2f, friction %.2f -> %.2f dBFS\n",a,b,h,k);
    }
}
