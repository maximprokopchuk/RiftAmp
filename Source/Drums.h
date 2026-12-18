#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
extern "C" const int16_t riftKitBegin[];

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

#include "KitIndex.h"
// MuldjordKit by Lars Muldjord, adapted under CC BY 4.0. See Licences/MuldjordKit.txt.
class Drums {
    enum Sound { leftKick,rightKick,snare,closed,opened,ride,bell,crashL,crashR,china,rack,floorTom,click };
    struct Voice {
        int start=0,length=0,sound=-1;
        float pos=0,rate=1,vol=0,fade=1;
    };
    static_assert(sizeof(kitGroup)/sizeof(int)==click+1);
    std::array<Voice,48> voices{};
    std::array<int,click> cursor{};
    int next=0,step=0,foot=0,barPair=0;
    float level=0,choke=0;
    double phase=0,sr=48000;
    bool running=false;
    void hit(Sound sound,float gain,float tune=1){
        if(sound==closed||sound==opened){
            for(auto& v:voices)if(v.sound==closed||v.sound==opened)v.fade=choke;
        }
        auto& v=voices[next];
        next=(next+1)%int(voices.size());
        v={0,2200,sound,0,float(48000/sr)*tune,gain,1};
        if(sound==click)return;
        const int base=kitGroup[sound],n=kitGroup[sound+1]-base;
        const int index=base+cursor[sound];
        cursor[sound]=(cursor[sound]+1)%n;
        v.start=kitFrame[index];v.length=kitFrame[index+1]-v.start;
    }
    void strike(const Groove& g,int pattern){
        const auto mask=uint32_t(1)<<(31-step);
        const bool strong=step%4==0;
        const float pulse=strong?1.f:step%2==0?.88f:.76f;
        const bool fill=step>=28 && g.metal!=7 && (g.kick!=0xAAAAAAAAu);
        if(g.metal==7){
            if(g.cymbal&mask)hit(click,.63f,step%16==0?1.49f:1.f);
            return;
        }
        if(g.kick&mask){hit(foot?rightKick:leftKick,.89f*pulse);foot^=1;}
        if(g.snare&mask)hit(snare,(pattern==5?.74f:.91f)*(step%4==3?.94f:1.f));
        if(fill&&step>=30)hit(step==30?rack:floorTom,step==30?.69f:.79f);
        const bool heavy=(pattern==3||pattern==4||pattern==7);
        // Keep the kick/snare grid fixed. Change the lead cymbal on phrase boundaries.
        if(step==0)hit(barPair%2?crashR:crashL,.95f);
        else if(step==16)hit(heavy?china:crashR,.85f);
        else if(step==28&&fill)hit(heavy?china:opened,.81f);
        else if((g.cymbal&mask)&&!fill){
            if(heavy&&step%8==0)hit(china,.79f);
            else if(g.metal==4)hit((step%8==4 || (step==14&&pattern==1))?bell:ride,.97f*pulse);
            else if(g.metal==3)hit(opened,.96f*pulse);
            else hit((step%8==6&&pattern!=11)?opened:closed,.99f*pulse);
        }
    }
public:
    void prepare(double rate){sr=std::clamp(rate,8000.,384000.);choke=float(std::exp(-1./(.007*sr)));reset();}
    void reset(){running=false;level=0;voices={};cursor={};foot=barPair=next=step=0;phase=0;}
    int position()const{return running ? ((step+31)%32) : -1;}
    void mixInto(float* l,float* r,int n,bool play,int pattern,int bpm,int volume){
        if(!play&&!running)return;
        if(play&&!running){running=true;phase=1;step=0;}
        auto& g=grooves[std::clamp(pattern,0,numGrooves-1)];
        const double tick=std::clamp(bpm,40,300)/(15.*sr);
        const float goal=play?.0066f*std::clamp(volume,0,100):0;
        const float slew=float(1./(.004*sr));
        for(int i=0;i<n;++i){
            if(play&&phase>=1.){phase-=1.;strike(g,pattern);step=(step+1)%32;if(!step)barPair^=1;}
            phase+=tick;
            level+=std::clamp(goal-level,-slew,slew);
            if(!play&&level<=0){reset();return;}
            float left=0,right=0;
            for(auto& v:voices)if(v.sound>=0){
                const int p=int(v.pos);
                if(p+1>=v.length||v.vol<.00005f){v.sound=-1;continue;}
                if(v.sound==click){
                    const float t=v.pos/48000.f;
                    const float a=v.vol*std::sin(8733.f*t)*std::exp(-120*t);
                    left+=a;right+=a;
                }else{
                    const auto* s=riftKitBegin+2*(v.start+p);
                    const float fraction=v.pos-p;
                    left+=(s[0]+(s[2]-s[0])*fraction)*(v.vol/32768.f);
                    right+=(s[1]+(s[3]-s[1])*fraction)*(v.vol/32768.f);
                }
                v.pos+=v.rate;v.vol*=v.fade;
            }
            l[i]=std::clamp(l[i]+level*(r?left:(left+right)*.5f),-.99f,.99f);
            if(r)r[i]=std::clamp(r[i]+level*right,-.99f,.99f);
        }
    }
};
}
