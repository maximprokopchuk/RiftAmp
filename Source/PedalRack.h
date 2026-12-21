#pragma once
#include "Engine.h"
#include <atomic>
#include <cstdint>
#include <mutex>

namespace rift {

struct PedalDial { const char *label,*unit; float lo,hi,init,step=1; };
struct Pedal {
    // Patch IDs are persistent. Always append new pedals before types.
    enum Type { Moss, Amber, Razor, Gate, Compressor, Limiter, Whammy, Harmony,
                Octave, Shimmer, Hall, Plate, Tape, PingPong, Digital, Ducking,
                Analog, Tri, Dimension, FET, Opto, VCA,
                Flanger, Tremolo, Vibrato, RingMod, Crusher, AutoWah, OctaveFuzz, types };
    using Dial=PedalDial;
    struct Model { const char *name,*family; unsigned colour; Dial controls[4]; };
    inline static constexpr Model models[]={
        {"Moss","Mid drive",0x71db96,{{"Drive","%",0,100,23},{"Tone","%",0,100,48},{"Level","dB",-18,18,4,.1f},{"Blend","%",0,100,100}}},
        {"Amber","Asymmetric drive",0xffc448,{{"Drive","%",0,100,35},{"Tone","%",0,100,57},{"Level","dB",-18,18,1,.1f},{"Blend","%",0,100,100}}},
        {"Razor","Tight drive",0xff7959,{{"Drive","%",0,100,18},{"Attack","%",0,100,62},{"Level","dB",-18,18,4,.1f},{"Blend","%",0,100,100}}},
        {"Latch","Noise gate",0x8ed4e4,{{"Threshold","dB",-90,-18,-56},{"Hold","ms",0,250,27},{"Release","ms",4,600,75},{"Range","dB",0,90,78}}},
        {"Press","Compressor",0xe99dca,{{"Threshold","dB",-48,0,-24},{"Ratio",":1",1,16,4,.1f},{"Attack","ms",.5f,80,12,.5f},{"Makeup","dB",0,24,4,.1f}}},
        {"Vault","Peak limiter",0xe2e1d4,{{"Input","dB",-12,24,3,.1f},{"Ceiling","dB",-18,0,-1,.1f},{"Release","ms",8,500,95},{"Warmth","%",0,100,10}}},
        {"Lift","Whammy",0xff667c,{{"Interval","st",-12,12,12},{"Sweep","%",0,100,100},{"Glide","ms",1,250,24},{"Blend","%",0,100,100}}},
        {"Twin","Harmonizer",0x9ca5fc,{{"Voice A","st",-12,12,7},{"Voice B","st",-12,12,-5},{"Balance","%",0,100,35},{"Blend","%",0,100,39}}},
        {"Atlas","Octaver",0x9dc66b,{{"Sub","%",0,100,68},{"Upper","%",0,100,14},{"Tone","%",0,100,52},{"Dry","%",0,100,80}}},
        {"Halo","Shimmer",0xd898ff,{{"Decay","s",.5f,12,5,.1f},{"Glow","%",0,100,45},{"Tone","%",0,100,62},{"Mix","%",0,100,28}}},
        {"Canyon","Hall reverb",0x76adff,{{"Decay","s",.5f,12,3,.1f},{"Pre-delay","ms",0,160,29},{"Tone","%",0,100,50},{"Mix","%",0,100,24}}},
        {"Alloy","Plate reverb",0x7de0ce,{{"Decay","s",.3f,8,2,.1f},{"Pre-delay","ms",0,160,12},{"Tone","%",0,100,70},{"Mix","%",0,100,22}}},
        {"Spool","Tape delay",0xe6a16c,{{"Time","ms",35,800,375},{"Feedback","%",0,90,37},{"Age","%",0,100,45},{"Mix","%",0,100,30}}},
        {"Ping Pong","Delay",0x4ccbd9,{{"Time","ms",20,1800,375},{"Feedback","%",0,92,32},{"Width","%",0,100,94},{"Mix","%",0,100,26}}},
        {"Digital","Delay",0x73a3f6,{{"Time","ms",20,1800,375},{"Feedback","%",0,92,32},{"High cut","Hz",1000,20000,18000,50},{"Mix","%",0,100,26}}},
        {"Ducking","Delay",0x8691ea,{{"Time","ms",20,1800,375},{"Feedback","%",0,92,32},{"Duck","%",0,100,65},{"Mix","%",0,100,26}}},
        {"Analog","Chorus",0x7acfa5,{{"Rate","Hz",.05f,6,.45f,.01f},{"Depth","%",0,100,46},{"Tone","%",0,100,54},{"Mix","%",0,100,26}}},
        {"Tri","Chorus",0x6dbacb,{{"Rate","Hz",.05f,6,.45f,.01f},{"Depth","%",0,100,46},{"Spread","%",0,100,75},{"Mix","%",0,100,26}}},
        {"Dimension","Chorus",0x9d8de2,{{"Rate","Hz",.05f,6,.45f,.01f},{"Depth","%",0,100,46},{"Width","%",0,100,83},{"Mix","%",0,100,26}}},
        {"FET","Compressor",0xea9876,{{"Input","dB",-12,24,5,.1f},{"Ratio",":1",1,20,4,.5f},{"Attack","ms",.1f,12,2,.1f},{"Release","ms",20,800,80}}},
        {"Opto","Compressor",0xefc682,{{"Reduction","%",0,100,38},{"Recovery","ms",80,1600,430},{"Makeup","dB",0,18,3,.1f},{"Mix","%",0,100,90}}},
        {"VCA","Compressor",0xc994bf,{{"Threshold","dB",-60,0,-18},{"Ratio",":1",1,20,3,.1f},{"Attack","ms",.5f,80,17,.5f},{"Release","ms",20,850,105}}},
        {"Flanger","Modulation",0x6adbde,{{"Rate","Hz",.1f,6,.3f,.1f},{"Depth","%",0,100,66},{"Feedback","%",-90,90,42},{"Mix","%",0,100,50}}},
        {"Tremolo","Modulation",0xf4a771,{{"Rate","Hz",.1f,18,4,.1f},{"Depth","%",0,100,72},{"Shape","%",0,100,22},{"Mix","%",0,100,100}}},
        {"Vibrato","Modulation",0x8db0ec,{{"Rate","Hz",.1f,12,5,.1f},{"Depth","%",0,100,17},{"Spread","%",0,100,0},{"Mix","%",0,100,100}}},
        {"Ring Mod","Ring modulator",0xf28bc5,{{"Frequency","Hz",10,2000,165},{"Shape","%",0,100,5},{"Tone","%",0,100,65},{"Mix","%",0,100,48}}},
        {"Bitcrusher","Lo-fi",0xbbe96a,{{"Bits","",2,16,6},{"Hold","",1,48,9},{"Tone","%",0,100,55},{"Mix","%",0,100,62}}},
        {"Auto-Wah","Envelope filter",0xf6d04a,{{"Sensitivity","%",0,100,48},{"Resonance","%",0,100,60},{"Release","ms",20,800,180},{"Mix","%",0,100,85}}},
        {"Octave Fuzz","Fuzz",0xeb7664,{{"Drive","%",0,100,52},{"Octave","%",0,100,72},{"Tone","%",0,100,42},{"Mix","%",0,100,88}}}
    };
    static_assert(std::size(models)==types);
    Type type=Moss;
    int id=0;
    bool enabled=true;
    std::array<float,4> value{};
    static Pedal make(Type t){
        Pedal p;p.type=t;
        for(int i=0;i<4;i++)p.value[i]=models[t].controls[i].init;
        return p;
    }
    // Suggested settings in the catalog. Insertion and old patches keep the
    // existing factory defaults until the player explicitly applies a recipe.
    static Pedal starter(Type t){
        static constexpr std::array<float,4> presets[]={
            {14,51,4,91},{38,53,1,77},{12,67,4,92},{-60,35,110,58},
            {-25,3,14,3},{1,-1.5f,110,8},{12,100,25,100},{7,-5,35,33},
            {55,9,47,85},{5.2f,36,59,23},{2.7f,32,49,21},{1.6f,15,62,18},
            {330,29,38,23},{375,36,93,24},{250,25,15000,23},{425,40,70,30},
            {.36f,42,46,29},{.49f,34,81,27},{.27f,16,85,18},
            {4,4,3.5f,92},{46,380,3,82},{-20,3,17,110},
            {.2f,79,56,48},{6,85,66,100},{4.2f,20,30,100},{110,20,52,55},
            {5,12,41,48},{62,71,115,78},{58,85,35,75}
        };
        static_assert(std::size(presets)==types);
        auto p=make(t);p.value=presets[t];return p;
    }
    const Model& model()const{return models[type];}
    void adjust(int i,float v){
        auto d=model().controls[i];
        value[i]=std::clamp(std::round(v/d.step)*d.step,d.lo,d.hi);
    }
};
struct PedalBoard {
    static constexpr int capacity=12;
    std::array<Pedal,capacity> slots{};
    int count=0,split=0;
    bool valid()const{
        if(count<0||count>capacity||split<0||split>count)return false;
        int taken=0;
        for(int i=0;i<count;++i){
            auto& p=slots[i];
            if(p.type<0||p.type>=Pedal::types||p.id<0||p.id>=capacity||(taken&(1<<p.id)))return false;
            taken|=1<<p.id;
            for(int j=0;j<4;j++){
                auto d=p.model().controls[j];
                if(!(p.value[j]>=d.lo&&p.value[j]<=d.hi))return false;
                const float steps=p.value[j]/d.step;
                if(std::abs(steps-std::round(steps))>.001f)return false;
            }
        }
        return true;
    }
    bool erase(int i){
        if(i<0||i>=count)return false;
        if(i<split)--split;
        for(int j=i;j<count-1;++j)slots[j]=slots[j+1];
        --count;return true;
    }
    // Position is the destination index in the final board.
    bool insert(Pedal p,int i,bool post){
        if(i<0||i>count||count>=capacity||(post?i<split:i>split))return false;
        int taken=0;
        for(int j=0;j<count;++j)taken|=1<<slots[j].id;
        p.id=0;while(taken&(1<<p.id))++p.id;
        for(int j=count;j>i;--j)slots[j]=slots[j-1];
        slots[i]=p;++count;if(!post)++split;
        return true;
    }
    bool add(Pedal::Type type,bool post){
        return type>=0&&type<Pedal::types&&insert(Pedal::make(type),post?count:split,post);
    }
    bool move(int from,int to,bool post){
        if(from<0||from>=count)return false;
        auto temp=*this;
        auto p=slots[from];temp.erase(from);
        if(!temp.insert(p,to,post))return false;
        temp.slots[to].id=p.id;*this=temp;return true;
    }
};

namespace pedals {
// A logical clear invalidates old taps immediately, independent of sample rate.
struct Ring {
    float* raw=nullptr;
    int size=0,at=0,filled=0;
    void bind(float*& ptr,int n){raw=ptr;ptr+=n;size=n;at=filled=0;}
    void push(float x){
        raw[at]=x;if(++at==size)at=0;
        if(filled<size)++filled;
    }
    float tap(float delay)const{
        const int d=int(delay);
        if(d>filled||d<1)return 0;
        const int a=at>=d?at-d:size+at-d,b=a?a-1:size-1;
        return mix(raw[a],d<filled?raw[b]:0.f,delay-d);
    }
};
// Long delays reuse the stereo tape/reverb arena first. Only slots assigned
// a 1.8 s delay need the additional frames, allocated before publication.
// Both segments are interleaved full-rate float. The valid count makes a
// reset constant time even if a different pedal previously owned this slot.
struct EchoLine {
    float *first=nullptr,*rest=nullptr;
    int capacity=0,split=0,pos=0,filled=0;
    int delay=0,target=0,fade=0,fadeLength=0;
    static int frames(float rate){return int(std::ceil(rate*1.8f))+1;}
    void bind(std::vector<float>& base,std::vector<float>& ext,float sr,float ms){
        first=base.data();rest=ext.data();split=int(base.size()/2);capacity=frames(sr);
        delay=target=int(std::round(ms*sr/1000.f));
        fadeLength=int(.012f*sr);
    }
    float* frame(int i)const{return i<split?first+2*i:rest+2*(i-split);}
    void push(float l,float r){
        auto* p=frame(pos);p[0]=l;p[1]=r;
        if(++pos==capacity)pos=0;
        if(filled<capacity)++filled;
    }
    void tap(int samples,float& l,float& r)const{
        if(samples>filled){l=r=0;return;}
        auto* p=frame(pos<samples?pos+capacity-samples:pos-samples);l=p[0];r=p[1];
    }
    // Crossfade between stationary heads, avoiding a pitch dive on time edits.
    void read(int samples,float& l,float& r){
        if(!fade&&samples!=delay){target=samples;fade=fadeLength;}
        tap(delay,l,r);
        if(fade){
            float a,b;tap(target,a,b);
            const float m=1.f-float(--fade)/fadeLength;
            l=mix(l,a,m);r=mix(r,b,m);
            if(!fade)delay=target;
        }
    }
};
struct Cell {
    Ring lane[2],diffuse[4],tank[8];
    EchoLine echo;
    double phase=0;
    float laps[8]{},loss[8]{},tail[8]{};
    One dark[8],hp[2],lp[2],dc[2];
    HalfbandPair os[2];
    float envelope=0,gain=1,wow=0,flutter=0,ratio[2]{1,1};
    int hold=0;
    bool open=false;
    std::array<float,4> knob{};
    float threshold=0,release=0,attack=0,floor=0,amount=0,cut=0,depth=0,level=0,blend=0;
};
class Unit {
    float sr=48000,speed=0,dcCut=0;
    std::vector<float> memory,extension;
    Cell s;
    Pitch voice[2][2];
    int kind=-1,update=0;
    bool settled=true,dirty=true;
    std::array<float,4> goal{};
    float lastExpression=-1;
    float coeff(float hz)const{return 1-std::exp(-2*pi*hz/sr);}
    float smooth(float ms)const{return 1-std::exp(-1000/(sr*ms));}
    void start(const Pedal& p){
        kind=p.type;s=Cell{};update=0;s.knob=goal=p.value;
        settled=dirty=true;
        auto* ptr=memory.data();
        if(kind==Pedal::Tape){
            for(auto& line:s.lane)line.bind(ptr,int(sr*.81f)+4);
        }else if(kind>=Pedal::PingPong&&kind<=Pedal::Ducking){
            s.echo.bind(memory,extension,sr,p.value[0]);
        }else if((kind>=Pedal::Analog&&kind<=Pedal::Dimension)||kind==Pedal::Flanger||kind==Pedal::Vibrato){
            for(auto& line:s.lane)line.bind(ptr,int(sr*.04f)+4);
        }else if(kind>=Pedal::Shimmer&&kind<=Pedal::Plate){
            for(auto& line:s.lane)line.bind(ptr,int(sr*.16f)+4);
            for(int i=0;i<4;i++)s.diffuse[i].bind(ptr,int(sr*(.0027f+i*.0017f))|1);
            constexpr float ms[]{.0297f,.0341f,.0397f,.0437f,.0481f,.0513f,.0587f,.0631f};
            for(int i=0;i<8;i++){
                s.laps[i]=float(int(ms[i]*sr*(kind==Pedal::Plate?.47f:1.f))|1);
                s.tank[i].bind(ptr,int(s.laps[i]+.001f*sr)+4);
            }
        }
        if(kind>=Pedal::Whammy&&kind<=Pedal::Shimmer){
            const int voices=kind==Pedal::Whammy||kind==Pedal::Shimmer?1:2;
            for(int i=0;i<voices;i++)for(auto& v:voice[i]){
                v.discard();v.lowTune=kind!=Pedal::Shimmer;
                v.tick(0,1);
            }
        }
        if(kind==Pedal::Gate)s.gain=lin(-p.value[3]);
    }
    void configure(float expression){
        auto [a,b,c,d]=s.knob;
        s.blend=d*.01f;
        if(kind<=Pedal::Razor){
            // Filters inside the shaper run at twice the host rate.
            s.threshold=coeff(.5f*(kind==Pedal::Moss?620.f:kind==Pedal::Amber?170.f:95.f+3.1f*b));
            s.amount=std::exp2(1.7f+a*.054f);
            s.cut=coeff(.5f*(kind==Pedal::Razor?7400.f:1200.f+70.f*b));
            s.level=lin(c);
        }else if(kind==Pedal::Gate){
            s.threshold=lin(a);s.release=smooth(c);s.attack=smooth(.6f);s.floor=lin(-d);
        }else if(kind==Pedal::Compressor){
            s.threshold=lin(a);s.amount=1/b-1;s.attack=smooth(c);s.release=smooth(110);s.level=lin(d);
        }else if(kind==Pedal::Limiter){
            s.level=lin(a);s.threshold=lin(b);s.release=smooth(c);
        }else if(kind==Pedal::Whammy){
            s.amount=std::exp2(a*b*expression/1200.f);s.attack=smooth(c);
        }else if(kind==Pedal::Harmony){
            s.ratio[0]=std::exp2(std::round(a)/12);s.ratio[1]=std::exp2(std::round(b)/12);
        }else if(kind==Pedal::Octave){
            s.ratio[0]=.5f;s.ratio[1]=2;s.cut=coeff(450+78*c);
        }else if(kind==Pedal::Tape){
            s.cut=coeff(11800-99*c);s.amount=b*.01f;
        }else if(kind==Pedal::FET){
            s.level=lin(a);s.threshold=lin(-18);s.amount=1/b-1;
            s.attack=smooth(c);s.release=smooth(d);
        }else if(kind==Pedal::Opto){
            s.level=lin(c);s.threshold=lin(-29);s.amount=-.009f*a;
            s.attack=smooth(16);s.release=smooth(b);s.cut=smooth(45);
        }else if(kind>=Pedal::Flanger){
            s.depth=b*.01f;
            s.amount=2*pi*a/sr;
            s.level=.01f*c;
            if(kind==Pedal::AutoWah){
                s.threshold=std::exp2(.06f*a);s.attack=smooth(3);s.release=smooth(c);
                s.floor=1.5f-1.31f*s.depth;
            }else if(kind==Pedal::OctaveFuzz){
                s.amount=std::exp2(2+.055f*a);s.cut=coeff(450+46*c);s.threshold=coeff(65);
            }else if(kind==Pedal::Crusher||kind==Pedal::RingMod){
                s.cut=coeff(500+115*c);
                if(kind==Pedal::Crusher)s.amount=std::exp2(std::round(a)-1);
            }
        }else if(kind==Pedal::VCA){
            s.threshold=lin(2*a);s.amount=.5f*(1/b-1);
            s.attack=smooth(c);s.release=smooth(d);
        }else if(kind>=Pedal::Analog&&kind<=Pedal::Dimension){
            s.amount=2*pi*a/sr;s.depth=b*.00001f*sr;s.level=c*.01f;
            s.cut=coeff(1000+83*c);
        }else if(kind>=Pedal::PingPong&&kind<=Pedal::Ducking){
            s.hold=int(std::round(goal[0]*sr/1000.f));s.amount=b*.01f;
            s.depth=c*.01f;s.cut=coeff(c);
            s.attack=smooth(2);s.release=smooth(95);
        }else{
            for(int i=0;i<8;i++)s.loss[i]=lin(-60*s.laps[i]/(sr*a));
            s.cut=coeff(1100+125*c);
            s.depth=kind==Pedal::Shimmer?.018f*sr:b*.001f*sr;
        }
    }
    float drive(int ch,float x){
        const float wet=s.os[ch].tick(x,[&](float v){
            const float edge=s.hp[ch].hp(v,s.threshold);
            float out=0;
            if(kind==Pedal::Moss)
                out=.23f*sat((edge+.10f*v)*s.amount)+.50f*v;
            if(kind==Pedal::Amber){
                const float f=(edge+.44f*v)*s.amount;
                out=.29f*(f>0?sat(f):.52f*sat(f/.52f))+.38f*v;
            }
            if(kind==Pedal::Razor)
                out=.17f*sat(edge*s.amount*1.6f)+.67f*edge;
            return s.lp[ch].lp(out,s.cut);
        });
        return mix(x,s.dc[ch].hp(wet,dcCut)*s.level,s.blend);
    }
    void dynamics(float& l,float& r){
        const float peak=std::max(std::abs(l),std::abs(r));
        if(kind==Pedal::Gate){
            if(peak>s.threshold*(s.open?.56f:1.f)){
                s.open=true;s.hold=int(s.knob[1]*.001f*sr);
            }else if(s.hold)--s.hold;
            else s.open=false;
            s.gain=mix(s.gain,s.open?1.f:s.floor,s.open?s.attack:s.release);
            l*=s.gain;r*=s.gain;
        }else if(kind==Pedal::Compressor){
            s.envelope=mix(s.envelope,peak,peak>s.envelope?s.attack:s.release);
            const float g=s.envelope<=s.threshold?s.level:s.level*std::pow(s.envelope/s.threshold,s.amount);
            l*=g;r*=g;
        }else{
            const float desired=s.threshold/std::max(s.threshold,peak*s.level);
            s.gain=std::min(desired,mix(s.gain,1.f,s.release));
            auto limit=[&](float x){
                float v=std::clamp(x*s.level*s.gain/s.threshold,-1.f,1.f);
                return s.threshold*mix(v,sat(v*1.5f),s.blend);
            };
            l=limit(l);r=limit(r);
        }
    }
    float pitch(int ch,float x){
        const float a=voice[0][ch].tick(x,s.ratio[0]);
        if(kind==Pedal::Whammy){
            // Fade to true dry as the treadle returns to unison.
            const float wet=std::min(1.f,100.f*std::abs(s.ratio[0]-1));
            return wet>0?mix(x,a,wet*s.blend):x;
        }
        const float b=voice[1][ch].tick(x,s.ratio[1]);
        if(kind==Pedal::Harmony)return mix(x,mix(a,b,.01f*s.knob[2]),s.blend);
        return x*s.blend+s.lp[ch].lp((a*s.knob[0]+b*s.knob[1])*.01f,s.cut);
    }
    void tape(float& l,float& r){
        const float age=s.knob[2]*.01f;
        const float t=sr*.001f*(s.knob[0]+age*(1.9f*std::sin(s.wow)+.15f*std::sin(s.flutter)));
        const float a=s.lp[0].lp(s.lane[0].tap(t),s.cut),b=s.lp[1].lp(s.lane[1].tap(t),s.cut);
        s.wow+=2*pi*.61f/sr;s.flutter+=2*pi*6.37f/sr;
        if(s.wow>=2*pi)s.wow-=2*pi;
        if(s.flutter>=2*pi)s.flutter-=2*pi;
        const float grit=1+3*age;
        s.lane[0].push(sat(grit*(l+s.amount*mix(a,b,.23f)))/grit);
        s.lane[1].push(sat(grit*(r+s.amount*mix(b,a,.23f)))/grit);
        l=mix(l,a,s.blend);r=mix(r,b,s.blend);
    }
    void echo(float& l,float& r,bool mono){
        float a,b;s.echo.read(s.hold,a,b);
        float sendL=l,sendR=r,wet=s.blend;
        if(kind==Pedal::PingPong){
            // Launch in the left channel. Width pans only the return, leaving
            // the two alternating feedback paths intact even in mono.
            sendL=.5f*(l+r)+b*s.amount;sendR=a*s.amount;
            const float mid=(a+b)*(mono?1.f:.5f),side=.5f*(a-b)*s.depth;
            a=mid+side;b=mid-side;
        }else{
            if(kind==Pedal::Digital){
                a=s.lp[0].lp(a,s.cut);b=s.lp[1].lp(b,s.cut);
            }else{
                const float peak=std::max(std::abs(l),std::abs(r));
                s.envelope=mix(s.envelope,peak,peak>s.envelope?s.attack:s.release);
                wet*=1-s.depth*std::min(1.f,s.envelope*8.f);
            }
            sendL+=s.amount*a;sendR+=s.amount*b;
        }
        s.echo.push(std::clamp(sendL,-16.f,16.f),std::clamp(sendR,-16.f,16.f));
        l=l*(1-s.blend)+wet*a;r=r*(1-s.blend)+wet*b;
    }
    void chorus(float& l,float& r){
        const float u=float(std::sin(s.phase));
        const float v=kind==Pedal::Tri?.8660254f*float(std::cos(s.phase)):0.f;
        s.phase+=s.amount;if(s.phase>=2*pi)s.phase-=2*pi;
        const float ms=.001f*sr;
        auto voiceMix=[&](int ch,float x){
            auto& line=s.lane[ch];
            const float pan=(ch?-1.f:1.f)*s.level;
            float y=0;
            if(kind==Pedal::Analog){
                const float tap=line.tap(14*ms+(ch?-1.f:1.f)*4.2f*s.depth*u);
                y=s.lp[ch].lp(sat(.9f*tap)/.9f,s.cut);
            }else if(kind==Pedal::Tri){
                // Three independent read heads with 120-degree LFO spacing.
                const float a=line.tap(11*ms+4*s.depth*u);
                const float b=line.tap(16*ms+4*s.depth*(v-.5f*u));
                const float c=line.tap(21*ms+4*s.depth*(-v-.5f*u));
                y=((1+pan)*a+b+(1-pan)*c)/3;
            }else{
                const float a=line.tap(8*ms+s.depth*u);
                const float b=line.tap(15*ms-s.depth*u);
                y=.5f*((1+pan)*a+(1-pan)*b);
            }
            line.push(x);
            return mix(x,y,s.blend);
        };
        l=voiceMix(0,l);r=voiceMix(1,r);
    }
    void motion(float& l,float& r){
        // One oscillator, detector or sample clock per stereo pair.
        float wave=0,g=0,norm=0;
        if(kind<=Pedal::RingMod){
            wave=float(std::sin(s.phase));
            if(kind==Pedal::Tremolo||kind==Pedal::RingMod){
                const float k=kind==Pedal::Tremolo?s.level:s.depth;
                wave=wave*(1+12*k)/(1+12*k*std::abs(wave));
            }
        }else if(kind==Pedal::Crusher){
            if(--s.hold<=0){
                s.hold=int(std::round(s.knob[1]));
                s.tail[0]=std::round(l*s.amount)/s.amount;
                s.tail[1]=std::round(r*s.amount)/s.amount;
            }
        }else if(kind==Pedal::AutoWah){
            const float peak=std::max(std::abs(l),std::abs(r));
            s.envelope=mix(s.envelope,peak,peak>s.envelope?s.attack:s.release);
            const float level=s.envelope*s.threshold;
            g=std::tan(pi*(240+2800*level/(1+level))/sr);
            norm=1/(1+g*(g+s.floor));
        }
        for(int i=0;i<2;++i){
            float& x=i?r:l;
            float y=x;
            switch(kind){
                case Pedal::Flanger:
                    y=s.lane[i].tap(sr*(.00035f+.0024f*s.depth*(1+wave)));
                    s.lane[i].push(std::clamp(x+s.level*y,-4.f,4.f));
                    y*=1-.4f*std::abs(s.level);break;
                case Pedal::Vibrato:{
                    const float w=i?float(std::sin(s.phase+s.level*pi)):wave;
                    y=s.lane[i].tap(sr*(.004f+.0035f*s.depth*w));s.lane[i].push(x);break;
                }
                case Pedal::Tremolo:y=x*(1-.5f*s.depth*(1+wave));break;
                case Pedal::RingMod:y=s.lp[i].lp(x*wave,s.cut);break;
                case Pedal::Crusher:y=s.lp[i].lp(s.tail[i],s.cut);break;
                case Pedal::AutoWah:{
                    // Topology-preserving state-variable bandpass.
                    const float band=norm*(s.tail[i]+g*(x-s.tail[i+2]));
                    s.tail[i]=2*band-s.tail[i];s.tail[i+2]+=2*g*band;
                    y=band*std::sqrt(s.floor);break;
                }
                case Pedal::OctaveFuzz:{
                    const float fuzz=s.os[i].tick(x,[&](float v){
                        const float edge=s.hp[i].hp(v,s.threshold);
                        return .32f*sat(s.amount*mix(edge,std::abs(edge),s.depth));
                    });
                    y=s.lp[i].lp(s.dc[i].hp(fuzz,dcCut),s.cut);break;
                }
            }
            x=mix(x,y,s.blend);
        }
        if(kind<=Pedal::RingMod){s.phase+=s.amount;if(s.phase>=2*pi)s.phase-=2*pi;}
    }
    void compress(float& l,float& r){
        // All detectors are stereo linked. FET tracks peaks with a driven
        // input, Opto combines fast and slow recovery, VCA measures power.
        const float peak=std::max(std::abs(l),std::abs(r));
        const float input=kind==Pedal::VCA?.5f*(l*l+r*r):kind==Pedal::FET?peak*s.level:peak;
        s.envelope=mix(s.envelope,input,input>s.envelope?s.attack:s.release);
        float detector=s.envelope;
        if(kind==Pedal::Opto){
            s.floor=mix(s.floor,input,input>s.floor?s.attack:s.cut);
            detector=mix(s.floor,s.envelope,.65f);
        }
        float g=detector<=s.threshold?1.f:std::pow(detector/s.threshold,s.amount);
        if(kind==Pedal::FET){
            g*=s.level;
            l=sat(l*g*.8f)*1.25f;r=sat(r*g*.8f)*1.25f;
        }else{
            if(kind==Pedal::Opto)g=mix(1.f,g*s.level,s.blend);
            l*=g;r*=g;
        }
    }
    void room(float& l,float& r){
        float send[2]{l,r};
        for(int j=0;j<2;++j){
            if(s.depth>=1)send[j]=s.lane[j].tap(s.depth);
            s.lane[j].push(j?r:l);
            for(int i=j;i<4;i+=2){
                auto& line=s.diffuse[i];
                const float tap=line.tap(float(line.size));
                const float v=send[j]-(kind==Pedal::Plate?.72f:.54f)*tap;
                line.push(v);send[j]=tap+(kind==Pedal::Plate?.72f:.54f)*v;
            }
        }
        // Orthogonal eight-line feedback matrix with independent damping,
        // gently modulated reads and two decorrelated output projections.
        const float wobble=sr*(kind==Pedal::Plate?.00012f:.00032f)*std::sin(s.wow);
        s.wow+=2*pi*.37f/sr;if(s.wow>=2*pi)s.wow-=2*pi;
        float sum=0,a=0,b=0;
        for(int i=0;i<8;i++){
            const float v=s.dark[i].lp(s.tank[i].tap(s.laps[i]+wobble*(i-3.5f)*.25f),s.cut);
            sum+=v;s.tail[i]=v;
            a+=(i&2)?v:-v;b+=(i&1)?v:-v;
        }
        for(int i=0;i<8;i++){
            float v=(s.tail[i]-.25f*sum)*s.loss[i];
            if(kind==Pedal::Shimmer&&i<2){
                const float upper=voice[0][i].tick(v+send[i]*.32f,2);
                v=mix(v,.90f*upper,.007f*s.knob[1]);
            }
            s.tank[i].push(std::clamp(v+((i&4)?.32f:-.32f)*send[i&1],-4.f,4.f));
        }
        l=mix(l,.48f*a,s.blend);r=mix(r,.48f*b,s.blend);
    }
public:
    void prepare(float rate){
        sr=rate;speed=smooth(6);dcCut=coeff(16);kind=-1;
        memory.resize(int(sr*1.64f)+32);
        std::vector<float>().swap(extension);
        for(auto& pair:voice)for(auto& v:pair)v.prepare(sr);
    }
    // Control thread only, before publishing a board. Once allocated the
    // extension never moves until the host stops and prepares the rack again.
    void reserveFor(Pedal::Type type){
        if(type>=Pedal::PingPong&&type<=Pedal::Ducking&&extension.empty())
            extension.resize(2*(EchoLine::frames(sr)-int(memory.size()/2)));
    }
    void reset(){kind=-1;}
    void run(const Pedal& p,float* left,float* right,int n,float expression) noexcept{
        if(!p.enabled){reset();return;}
        if(kind!=p.type){
            start(p);
            if(kind==Pedal::Whammy)s.ratio[0]=std::exp2(s.knob[0]*s.knob[1]*expression/1200.f);
        }
        // Keep the 16-frame coefficient clock phase across host blocks. A
        // stationary board can reuse its coefficients, including the eight
        // reverb decay exponents. Stop smoothing only at an exact FP fixed
        // point, so the final controls match a continuously running smoother.
        if(goal!=p.value){goal=p.value;settled=false;}
        for(int i=0;i<n;++i){
            if(!settled){
                const auto before=s.knob;
                for(int j=0;j<4;++j)s.knob[j]=mix(s.knob[j],goal[j],speed);
                settled=before==s.knob;dirty=true;
            }
            if(!update){
                if(dirty||(kind==Pedal::Whammy&&lastExpression!=expression)){
                    configure(expression);lastExpression=expression;dirty=false;
                }
                update=16;
            }
            --update;
            auto safe=[](float x){return std::isfinite(x)?std::clamp(x,-16.f,16.f):0.f;};
            float l=safe(left[i]),r=right?safe(right[i]):l;
            if(kind<=Pedal::Razor){l=drive(0,l);r=right?drive(1,r):l;}
            else if(kind<=Pedal::Limiter)dynamics(l,r);
            else if(kind<=Pedal::Octave){
                if(kind==Pedal::Whammy){
                    s.ratio[0]=mix(s.ratio[0],s.amount,s.attack);
                    if(std::abs(s.ratio[0]-s.amount)<.00015f)s.ratio[0]=s.amount;
                    if(s.amount==1&&std::abs(s.ratio[0]-1)<.001f)s.ratio[0]=1;
                }
                l=pitch(0,l);r=right?pitch(1,r):l;
            }else if(kind<=Pedal::Plate)room(l,r);
            else if(kind==Pedal::Tape)tape(l,r);
            else if(kind<=Pedal::Ducking)echo(l,r,!right);
            else if(kind<=Pedal::Dimension)chorus(l,r);
            else if(kind<=Pedal::VCA)compress(l,r);
            else motion(l,r);
            if(right){left[i]=safe(l);right[i]=safe(r);}
            else left[i]=safe(.5f*(l+r));
        }
    }
};
}

// Control writers serialize off the audio thread. The callback reads a bounded,
// all-atomic snapshot once per block. It never waits for a concurrent editor and
// uses the previous board for *both* stages if a publication is in progress.
class PedalRack {
    static_assert(std::atomic<int>::is_always_lock_free);
    using Board=PedalBoard;
    using Words=std::array<int,2+7*Board::capacity>;
    static constexpr int magic=0x46583130;
    std::array<std::atomic<int>,2+7*Board::capacity> wire{};
    std::atomic<int> serial{0},session{0};
    // Host program changes can run on the audio thread. Publish an empty
    // board without taking the editor lock or reserving any delay buffers.
    std::atomic<bool> emptyOverride{false};
    mutable std::mutex guard;
    Board saved,live;
    int seen=-1,previousSession=-1;
    unsigned layout=0;
    int enabled=0;
    bool postGuard=false;
    bool prepared=false,active=false;
    float expression=1;
    std::array<pedals::Unit,Board::capacity> effects;
    void reserveFor(const Board& board){
        for(int i=0;i<board.count;++i){
            const auto& p=board.slots[i];
            effects[p.id].reserveFor(p.type);
        }
    }
    // Legacy slots use tenths. Only the new chorus rates need hundredths.
    static int scale(const Pedal& p,int j){return p.model().controls[j].step<.1f?100:10;}
    static Words encode(const Board& b){
        Words w{};w[0]=b.count;w[1]=b.split;
        for(int i=0,k=2;i<b.count;++i){
            const auto& p=b.slots[i];
            w[k++]=p.type;w[k++]=p.id;w[k++]=int(p.enabled);
            for(int j=0;j<4;++j)w[k++]=int(std::round(p.value[j]*scale(p,j)));
        }
        return w;
    }
    static bool decode(const Words& w,Board& b){
        if(w[0]<0||w[0]>Board::capacity)return false;
        b.count=w[0];b.split=w[1];
        for(int i=0,k=2;i<b.count;++i){
            if(w[k]<0||w[k]>=Pedal::types||(w[k+2]&~1))return false;
            auto& p=b.slots[i];
            p.type=Pedal::Type(w[k++]);p.id=w[k++];p.enabled=w[k++]!=0;
            for(int j=0;j<4;++j)p.value[j]=float(w[k++])/scale(p,j);
        }
        for(int k=2+7*b.count;k<int(w.size());++k)if(w[k])return false;
        return b.valid();
    }
    void readBoard(){
        if(emptyOverride.load()){
            if(live.count){
                for(auto& unit:effects)unit.reset();
                live={};enabled=0;postGuard=false;++layout;
            }
            seen=-1;
            return;
        }
        const int version=serial.load();
        if(version==seen||(version&1))return;
        Words words{};
        for(size_t i=0;i<words.size();++i)words[i]=wire[i].load();
        Board next;
        const int generation=session.load();
        if(serial.load()!=version||!decode(words,next))return;
        int reused=0;
        for(int i=0;i<next.count;i++)
            for(int j=0;j<live.count;j++)
                if(next.slots[i].id==live.slots[j].id&&(i<next.split)==(j<live.split))
                    reused|=1<<next.slots[i].id;
        if(generation!=previousSession)reused=0;
        bool changed=next.count!=live.count||next.split!=live.split;
        postGuard=false;enabled=0;
        for(int i=0;i<next.count;++i){
            const auto& a=next.slots[i];
            const auto& b=live.slots[i];
            changed|=a.id!=b.id||a.type!=b.type||a.enabled!=b.enabled;
            enabled+=a.enabled;
            postGuard|=i>=next.split&&a.enabled;
        }
        if(changed)++layout;
        previousSession=generation;
        for(int i=0;i<Board::capacity;++i)if(!(reused&(1<<i)))effects[i].reset();
        live=next;seen=version;
    }
    void run(int start,int end,float* l,float* r,int n) noexcept{
        if(!active||!l)return;
        for(int i=start;i<end;i++){
            const auto& p=live.slots[i];
            effects[p.id].run(p,l,r,n,expression);
        }
    }
public:
    PedalRack(){set({});}
    // Off-callback API. IDs preserve the state of unaffected units on reorder.
    void clearForProgram() noexcept {emptyOverride.store(true);}
    int revision()const{return serial.load()+int(emptyOverride.load());}
    Board board()const{std::lock_guard<std::mutex> lock(guard);return emptyOverride.load()?Board{}:saved;}
    bool set(const Board& b,bool fresh=false){
        if(!b.valid())return false;
        const auto w=encode(b);
        std::lock_guard<std::mutex> lock(guard);
        if(prepared)reserveFor(b);
        serial.fetch_add(1);saved=b;
        if(fresh)session.fetch_add(1);
        for(size_t i=0;i<w.size();++i)wire[i]=w[i];
        serial.fetch_add(1);emptyOverride.store(false);return true;
    }
    template<class Stream>void write(Stream& stream)const{
        auto w=encode(board());
        stream.writeInt(magic);
        for(int v:w)stream.writeInt(v);
    }
    template<class Stream>static bool readPatch(Stream* stream,Board& next){
        Words w{};
        if(stream&&stream->getNumBytesRemaining()>=int(4+4*w.size())&&stream->readInt()==magic){
            for(int& v:w)v=stream->readInt();
            return decode(w,next);
        }
        return false;
    }
    template<class Stream>bool restore(Stream* stream){
        Board next;
        if(readPatch(stream,next))return set(next,true);
        set({});return false;
    }
    void prepare(double rate){
        std::lock_guard<std::mutex> lock(guard);
        float sr=std::clamp(float(rate),8000.f,384000.f);
        for(auto& effect:effects)effect.prepare(sr);
        reserveFor(saved);
        prepared=true;active=false;seen=-1;
    }
    // Audio thread only, call pre() and post() around the complete existing rig.
    void discardTails() noexcept {for(auto& u:effects)u.reset();}
    unsigned topology()const noexcept{return layout;}
    int activeCount()const noexcept{return active?enabled:0;}
    void setExpression(float amount) noexcept{
        expression=std::isfinite(amount)?std::clamp(amount,0.f,1.f):1.f;
    }
    void pre(float* l,float* r,int n,bool power=true) noexcept{
        if(!prepared)return;
        readBoard();
        if(active&&!power)for(auto& u:effects)u.reset();
        active=power;
        run(0,live.split,l,r,n);
    }
    void post(float* l,float* r,int n) noexcept{
        if(!active||!l)return;
        run(live.split,live.count,l,r,n);
        // POST can add gain after the main rig's output guard. Leave normal
        // samples and every sample of an empty or bypassed post chain untouched.
        if(!postGuard)return;
        auto protect=[](float x){
            const float a=std::abs(x);
            return a<=.94f?x:std::copysign(.94f+.055f*sat((a-.94f)/.055f),x);
        };
        for(int i=0;i<n;++i){l[i]=protect(l[i]);if(r)r[i]=protect(r[i]);}
    }
};
}
