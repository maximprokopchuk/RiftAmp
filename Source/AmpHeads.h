#pragma once
#include "Power.h"

namespace rift {
// Index zero is the original RIFT circuit. These indices are saved in sessions.
enum class Head { Rift, Crown, Caldera, Forge, Summit, Razor, Strike, Count };
inline constexpr int headCount=int(Head::Count);
inline constexpr const char* headNames[]={"RIFT","Crown 80","Caldera","Forge 51","Summit C","Razor","Strike"};
static_assert(sizeof(headNames)/sizeof(*headNames)==headCount);
// File IDs are append-only. The five visible choices have their own dense indices.
inline constexpr int catalogue[]={0,1,2,3,int(Head::Strike)};
inline constexpr int catalogueSize=int(std::size(catalogue));
inline constexpr int catalogueIndex(int head){
    for(int i=0;i<catalogueSize;i++)if(catalogue[i]==head)return i;
    return -1;
}
inline constexpr bool singleChannel(int head){return head==int(Head::Strike);}

// One coefficient set per oversampling lane. All nonlinear stages run at the
// selected internal rate, including supply compression and interstage filters.
struct HeadSettings {
    Head id=Head::Rift;
    PowerCurve power;
    IronModel iron;
    float quick=0,slow=0;
    float input=0,bright=0,coupling=0,pole=0,dc=0,output=0,attack=0,release=0;
    float gainIn=1,brightMix=0,low=1,high=1,middle=1;
    void prepare(Head selected,float rate){
        id=selected;iron.prepare(int(selected),rate);
        quick=1-std::exp(-1.f/(.0018f*rate));
        slow=1-std::exp(-1.f/(.072f*rate));
        if(id==Head::Rift)return;
        auto k=[=](float f){return 1.f-std::exp(-2*pi*f/rate);};
        auto setup=[&](float hp,float shelf,float link,float lp,float top,float ms,float recovery){
            input=k(hp);bright=k(shelf);coupling=k(link);pole=k(lp);output=k(top);
            attack=k(1000/(2*pi*ms));release=k(1000/(2*pi*recovery));dc=k(18);
        };
        switch(id){
            case Head::Crown:   setup(57, 1340, 87, 5100, 7900, 11, 92);break;
            case Head::Caldera: setup(62,  410, 46, 3650, 5800, 19,140);break;
            case Head::Forge:   setup(99, 735,122, 4960, 8800,  4, 38);break;
            case Head::Summit:  setup(75, 1560,132, 4090, 7200,  8, 63);break;
            case Head::Strike:  setup(118,1050,158, 4920, 7650,1.3f,15);break;
            case Head::Razor:   setup(113,1080,171, 4780, 7650,1.3f,16);break;
            default:break;
        }
    }
    void update(const Values& v,int ch){
        if(id==Head::Rift)return;
        const float db=ch==0?-12.f:ch==1?-2.f:7.f;
        gainIn=lin(db+v[gain]*(ch==0?2.3f:2.85f));
        brightMix=(10-v[gain])*.115f;
        if(id==Head::Summit){
            low=.47f*lin((v[bass]-5)*2.1f);
            middle=lin((v[mid]-5)*1.3f);
            high=1.38f*lin((v[treble]-5)*1.95f);
        }
    }
};

// Average the first, hardest driven valve over the input excursion.
// This primitive integrates sat() including its flat regions beyond ±3.
struct StrikeValve {
    static constexpr float bias=.17f;
    float last=bias;
    double area=primitive(bias);
    static double primitive(double x){
        constexpr double atRail=.5+(4./3.)*1.3862943611198906; // integral from 0 to 3
        if(std::abs(x)>=3.)return atRail+(std::abs(x)-3.);
        return x*x/18.+(4./3.)*std::log1p(x*x/3.);
    }
    float tick(float x){
        x+=bias;
        const double next=primitive(x);
        const double delta=double(x)-last;
        const float y=std::abs(delta)<.0001f?sat(.5f*(x+last)):float((next-area)/delta);
        last=x;area=next;
        return y-sat(bias);
    }
};

struct HeadStages {
    StrikeValve strikeValve;
    One input,bright,low,link,roll,dc1,dc2,dc3,dc4,top;
    float supply=0;
    PowerEnvelope response;
    static float tube(float x,float bias){return sat(x+bias)-sat(bias);}
    float powerStage(float u,const HeadSettings& k,float master,float stress,float drive){
        const float draw=std::abs(u)*(.4f+.095f*master);
        supply+=(draw-supply)*(draw>supply?k.attack:k.release);
        if(k.power.modified)
            return top.lp(response.tick(u*drive*(.7f+.115f*master),draw,supply,stress,k.power,k.quick,k.slow,k.iron),k.output);
        return top.lp(sat(u*drive*(.7f+.115f*master)/(1+stress*supply)),k.output);
    }
    float tick(float x,const HeadSettings& k,int ch,float master){
        const float g=k.gainIn;
        x=input.hp(x,k.input);
        switch(k.id){
            case Head::Crown:{
                // Bright cap across the gain pot, then a cold biased stage.
                // Keep part of the uncompressed first stage at crunch settings.
                const float bite=bright.hp(x,k.bright);
                float y=dc1.hp(tube((x+k.brightMix*bite)*g*.53f,.15f),k.dc);
                if(ch){
                    float cold=link.hp(tube(roll.lp(y,k.pole)*2.15f,-.79f),k.coupling);
                    y=ch==1?.68f*cold+.32f*y:dc2.hp(tube(cold*1.68f,.25f),k.dc);
                }
                return 1.04f*powerStage(y,k,master,.48f,1.22f);
            }
            case Head::Caldera:{
                // Broad low end, late saturation and a slower, softer supply.
                float y=dc1.hp(tube((x+.27f*bright.hp(x,k.bright))*g*.68f,.18f),k.dc);
                if(ch){
                    const float u=roll.lp(link.hp(y,k.coupling),k.pole);
                    y=dc2.hp(tube(u*2.7f,-.49f),k.dc);
                    if(ch==2)y=dc3.hp(tube(y*2.42f+.32f*u,.14f),k.dc);
                }
                return 1.02f*powerStage(y,k,master,.87f,1.55f);
            }
            case Head::Forge:{
                // Stagger the bass cuts between cascaded high-gain stages.
                // The short supply recovery keeps successive low attacks apart.
                const float high=bright.hp(x,k.bright);
                float y=dc1.hp(tube((x+.54f*high)*g*.86f,.24f),k.dc);
                if(ch){
                    y=link.hp(tube(y*1.75f,-.32f),k.coupling);
                    y=dc2.hp(tube(roll.lp(y,k.pole)*1.66f,.41f),k.dc);
                    if(ch==2)y=dc3.hp(tube(y*1.95f,-.19f),k.dc);
                }
                return .79f*powerStage(y,k,master,.21f,1.14f);
            }
            case Head::Summit:{
                // Three bands drive the cascade. The post-distortion contour
                // stays fixed, so turning Bass up also changes compression.
                float y=dc1.hp(tube(x*g*.46f,.09f),k.dc);
                const float lo=low.lp(y,k.coupling),hi=bright.hp(y,k.bright);
                y=k.low*lo+k.middle*(y-lo-hi)+k.high*hi;
                if(ch){
                    y=dc2.hp(tube(y*2.38f,-.23f),k.dc);
                    const float drive=roll.lp(link.hp(y,k.coupling),k.pole);
                    y=dc3.hp(tube(drive*1.82f,.35f),k.dc);
                    if(ch==2)y=dc4.hp(tube(y*1.67f,-.1f),k.dc);
                }
                return 1.15f*powerStage(y,k,master,.30f,1.2f);
            }
            case Head::Strike:
            case Head::Razor:{
                // Keep an unsquashed pick path in parallel with a pair of
                // differently biased stages. Bass is limited between them,
                // then restored at the stack after the stiff output stage.
                const float bite=bright.hp(x,k.bright);
                const float pre=x+.72f*bite;
                const float inputDrive=pre*g*.57f;
                const float first=k.id==Head::Strike?strikeValve.tick(inputDrive)
                                                   :tube(inputDrive,.17f);
                float y=dc1.hp(first,k.dc);
                if(ch){
                    const float cut=link.hp(y,k.coupling);
                    const float body=roll.lp(cut,k.pole);
                    const float cold=dc2.hp(tube(body*2.35f,-.58f),k.dc);
                    const float snap=dc3.hp(tube((body+.29f*cut)*1.23f,.22f),k.dc);
                    if(ch==2){
                        const float grind=dc4.hp(tube(cold*2.12f+.21f*snap,.32f),k.dc);
                        y=.76f*grind+.24f*snap;
                    }else y=.52f*cold+.48f*snap;
                }
                return .83f*powerStage(y,k,master,.095f,1.07f);
            }
            default:return x;
        }
    }
};

inline void voiceStack(Filter (&f)[5],Head id,float sr,const Values& v,int ch){
    const float b=v[bass]-5,m=v[mid]-5,t=v[treble]-5,p=v[presence]-5,d=v[depth]-5;
    switch(id){
        case Head::Crown:
            f[0].design(sr,158,.68f,1.65f*b-1.6f);
            f[1].design(sr,1010,.86f,1.8f*m+1.4f);
            f[2].design(sr,2260,.76f,1.6f*t+.8f);
            f[3].design(sr,3550,.78f,1.55f*p-.7f);
            f[4].design(sr,112,1.06f,1.45f*d-1.2f);break;
        case Head::Caldera:
            f[0].design(sr,173,.78f,1.8f*b+1.75f);
            f[1].design(sr,625,.74f,2.1f*m-5.8f);
            f[2].design(sr,1920,.63f,1.7f*t-.55f);
            f[3].design(sr,3770,.71f,1.8f*p+1.45f);
            f[4].design(sr,86,1.08f,1.65f*d+1.9f);break;
        case Head::Forge:
            f[0].design(sr,146,.92f,1.55f*b-.8f);
            f[1].design(sr,515,.88f,1.94f*m-2.6f);
            f[2].design(sr,1390,.75f,1.52f*t+2.55f);
            f[3].design(sr,4100,.94f,1.65f*p+1.4f);
            f[4].design(sr,104,1.21f,1.83f*d+3.45f);break;
        case Head::Summit:
            f[0].design(sr,80,1.02f,3.8f+1.5f*d);
            f[1].design(sr,240,1.1f,1.45f);
            f[2].design(sr,750,.95f,-6.7f);
            f[3].design(sr,2200,1.1f,2.15f);
            f[4].design(sr,6600,.72f,1.65f*p+.8f);break;
        case Head::Strike:
        case Head::Razor:
            f[0].design(sr,154,.91f,1.46f*b+.55f);
            f[1].design(sr,420,.82f,1.85f*m-3.85f);
            // Strike handles these two controls in its transient contour.
            if(id==Head::Razor){
                f[2].design(sr,1780,.86f,1.38f*t+3.4f);
                f[3].design(sr,3120,1.04f,1.56f*p+1.15f);
            }
            f[4].design(sr,103,1.06f,1.46f*d+2.35f);break;
        default:
            f[0].design(sr,135,.67f,1.7f*b);
            f[1].design(sr,ch==0?520:750,.83f,1.95f*m-(ch==0?1:3.1f));
            f[2].design(sr,2370,.68f,1.48f*t);
            f[3].design(sr,4230,.76f,1.5f*p);
            f[4].design(sr,91,1.04f,1.45f*d);break;
    }
}
}
