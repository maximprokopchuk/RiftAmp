#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace rift {
// Two bars of 4/4. Each bit is one sixteenth. The first step is the high bit.
struct Groove { const char* name; uint32_t kick, snare, cymbal; int metal; };
inline constexpr Groove grooves[] = {
    {"Groove Metal",   0xA499A4B2u,0x08080808u,0xAAAAAAAAu,2},
    {"Double Kick",    0xFFFFFFFFu,0x08080808u,0xAAAAAAA8u,4},
    {"Thrash",         0xB2B2B2BAu,0x44444444u,0xAAAAAAAAu,3},
    {"Djent",          0xE1268493u,0x00800080u,0x88888888u,4},
    {"Breakdown",      0xC20490C0u,0x00800080u,0x88888888u,3},
    {"Blast Beat",     0xAAAAAAAAu,0x55555555u,0xAAAAAAAAu,4},
    {"Death Metal",    0xF3F3FFF3u,0x22224444u,0xAAAA8888u,4},
    {"Metalcore",      0xD4B2C32Du,0x08080080u,0xAAAA8888u,3},
    {"Doom",           0x81028201u,0x00800080u,0x88888888u,4},
    {"D-Beat",         0x8A8A8A8Au,0x22222222u,0xAAAAAAAAu,3},
    {"Hard Rock",      0x80A092A0u,0x08080808u,0xAAAAAAAAu,2},
    {"Funk Rock",      0x92A490A6u,0x08080808u,0xBBBBBBBBu,2},
    {"Click",          0,0,0x88888888u,7}
};
inline constexpr int numGrooves=int(sizeof(grooves)/sizeof(grooves[0]));

class Drums {
    // Synthesise a small kit at a fixed rate once, then resample voices in the callback.
    struct Kit {
        std::array<std::vector<float>,8> sample;
        Kit(){
            const float length[]={.38f,.46f,.10f,.42f,.64f,1.35f,.48f,.05f};
            uint32_t seed=61793;
            for(int k=0;k<8;++k){
                auto& s=sample[k];s.resize(size_t(48000*length[k])+2);
                float last=0,lo=0;
                for(size_t i=0;i+2<s.size();++i){
                    float t=float(i)/48000.f;
                    seed=seed*1664525u+1013904223u;
                    const float n=float(seed>>8)/8388608.f-1.f;
                    lo+=.31f*(n-lo);
                    const float bright=n-last;last=n;
                    auto osc=[t](float f,float drop,float speed){
                        return std::sin(6.2831853f*(f*t+drop/speed*(1-std::exp(-t*speed))));
                    };
                    float a=0;
                    if(k==0){
                        a=.92f*osc(54,142,87)*std::exp(-15*t)+.32f*osc(103,201,133)*std::exp(-39*t)
                          +(.42f*bright+.32f*osc(3200,760,190))*std::exp(-446*t);
                    }else if(k==1){
                        a=(.51f*osc(192,96,60)+.22f*osc(332,58,66))*std::exp(-24*t)
                          +(.55f*(n-lo)+.42f*lo)*std::exp(-16*t)+.46f*bright*std::exp(-260*t);
                    }else if(k==6){
                        a=(.78f*osc(97,75,47)+.32f*osc(147,88,36))*std::exp(-13*t)+.19f*n*std::exp(-104*t);
                    }else if(k==7){
                        a=.64f*osc(1390,0,1)*std::exp(-120*t);
                    }else{
                        const float metal=osc(5941,62,20)+.7f*osc(8237,41,20)+.53f*osc(10511,32,12);
                        a=(.145f*bright+.096f*(n-lo)+.052f*metal)*std::exp(-6.f*t/length[k]);
                        if(k==4)a+=.111f*osc(3087,53,60)*std::exp(-13*t);
                        if(k==5)a+=.17f*(n-lo)*std::exp(-4.3f*t);
                    }
                    s[i]=std::tanh(1.7f*a)*std::min(1.f,float(i)/8.f)*std::min(1.f,float(s.size()-i-2)/140.f);
                }
            }
        }
    };
    static const Kit& shared(){static const Kit k;return k;}
    const Kit& kit=shared();
    struct Voice {int sound=-1;float pos=0,rate=1,vol=0,pan=0;};
    std::array<Voice,32> voices{};
    int next=0,step=0;
    float level=0;
    double phase=0,sr=48000;
    bool running=false;
    void hit(int sound,float gain,float pan=0,float tune=1){
        voices[next]={sound,0,float(48000/sr)*tune,gain,pan};
        next=(next+1)%int(voices.size());
    }
    void strike(const Groove& g){
        const auto mask=uint32_t(1)<<(31-step);
        const bool strong=step%4==0;
        const float pulse=strong?1.f:step%2==0?.89f:.77f;
        const bool fill=step>=28 && g.metal!=7 && (g.kick!=0xAAAAAAAAu);
        if(g.kick&mask)hit(0,.84f*pulse,0,step%2?.985f:1.0f);
        if(g.snare&mask)hit(1,.79f,0,step%4?.997f:1.015f);
        if(fill && step>=30)hit(6,.53f,step==30?-.2f:.25f,step==30?1.37f:1.f);
        if(g.metal==7){
            if(g.cymbal&mask)hit(7,strong?.76f:.62f,0,step%16==0?1.49f:1.f);
        }else if(step==0)hit(5,.64f,-.21f);
        else if((g.cymbal&mask)&&!fill)hit(g.metal,.56f*pulse,g.metal==4?.21f:-.17f,1+.008f*(step%3));
        else if(step==28)hit(3,.51f,-.14f);
    }
public:
    void prepare(double rate){sr=rate;reset();}
    void reset(){running=false;level=0;voices={};next=step=0;phase=0;}
    int position()const{return running ? ((step+31)%32) : -1;}
    void mixInto(float* l,float* r,int n,bool play,int pattern,int bpm,int volume){
        if(!play&&!running)return;
        if(play&&!running){running=true;phase=1;step=0;}
        auto& g=grooves[std::clamp(pattern,0,numGrooves-1)];
        const double tick=std::clamp(bpm,40,300)/(15.*sr);
        const float goal=play?.005f*std::clamp(volume,0,100):0;
        const float slew=float(1./(.004*sr));
        for(int i=0;i<n;++i){
            if(play&&phase>=1.){phase-=1.;strike(g);step=(step+1)%32;}
            phase+=tick;
            level+=std::clamp(goal-level,-slew,slew);
            if(!play&&level<=0){reset();return;}
            float left=0,right=0;
            for(auto& v:voices)if(v.sound>=0){
                auto& s=kit.sample[v.sound];
                auto p=size_t(v.pos);
                if(p+1>=s.size()){v.sound=-1;continue;}
                float a=(s[p]+(s[p+1]-s[p])*(v.pos-float(p)))*v.vol;
                left+=a*(1-v.pan);right+=a*(1+v.pan);v.pos+=v.rate;
            }
            l[i]=std::clamp(l[i]+level*(r?left:(left+right)*.5f),-.99f,.99f);
            if(r)r[i]=std::clamp(r[i]+level*right,-.99f,.99f);
        }
    }
};
}
