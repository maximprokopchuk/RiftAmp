#pragma once
#include "Beat.h"
#include <array>
#include <atomic>
#include <mutex>
#include <vector>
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
        int start=0,length=0,sound=-1,delay=0,group=0;
        float transient=0;
        float pos=0,rate=1,vol=0,fade=1;
    };
    static_assert(sizeof(kitGroup)/sizeof(int)==click+1);
    std::array<Voice,48> voices{};
    std::array<int,click> cursor{};
    int next=0,step=0,foot=0,barPair=0;
    float level=0,choke=0;
    double phase=0,sr=48000;
    bool running=false;
    using Phrase=DrumPhrase;
    using Grid=std::array<Phrase,numGrooves>;
    // Session/UI writers serialize changes. A beat never waits for the UI.
    struct Published {
        std::atomic<std::uint64_t> rows[Phrase::lanes]{};
        std::atomic<unsigned> muted{0},generation{0};
        std::atomic<bool> changed{false};
        void set(const Phrase& value,bool custom){
            ++generation;
            for(int i=0;i<Phrase::lanes;++i)rows[i]=value.rows[i];
            muted=value.muted;
            changed=custom;
            ++generation;
        }
        bool read(Phrase& out)const noexcept{
            const unsigned id=generation;
            if(id&1u)return false;
            for(int i=0;i<Phrase::lanes;++i)out.rows[i]=rows[i];
            out.muted=muted;
            return generation==id;
        }
    };
    mutable std::mutex editing;
    Grid patterns;
    std::array<Published,numGrooves> published{};
    std::atomic<std::uint64_t> levels{DrumMix{}.pack()};
    DrumMix mix;
    std::uint32_t seed=1;
    float punchDecay=0;
    std::array<float,5> smooth{{1,1,1,1,0}};
    float randomUnit()noexcept{
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>8)*(1.f/8388608.f)-1.f;
    }
    // A compact stereo room. Cross-fed early reflections into two damped
    // recirculating paths. Clearing only resets valid history, even on stop.
    struct Room {
        std::vector<float> l,r;
        int a=0,b=0,c=0,d=0,index=0,valid=0;
        float tl=0,tr=0,filter=0;
        void prepare(double rate){
            a=int(.0113*rate);b=int(.0167*rate);c=int(.0307*rate);d=int(.0379*rate);
            l.resize(d+1);r.resize(d+1);
            filter=float(1.-std::exp(-32000./rate));
            clear();
        }
        void clear()noexcept{index=valid=0;tl=tr=0;}
        float read(const std::vector<float>& line,int offset)const noexcept{
            if(valid<offset)return 0;
            return line[index>=offset?index-offset:index-offset+d+1];
        }
        void add(float& left,float& right,float amount)noexcept{
            if(!d)return;
            const float x=read(l,c),y=read(r,d);
            tl+=filter*(x+y-tl);tr+=filter*(x-y-tr);
            if(std::abs(tl)<1.e-15f)tl=0;
            if(std::abs(tr)<1.e-15f)tr=0;
            l[index]=left+.325f*tl;r[index]=right+.325f*tr;
            left+=amount*(.32f*read(r,a)+.24f*read(l,b)+.25f*tl);
            right+=amount*(.30f*read(l,b)+.25f*read(r,a)+.25f*tr);
            if(++index>d)index=0;
            if(valid<d)++valid;
        }
    } room;

    void hit(Sound sound,float gain,float tune=1){
        float offset=0;
        if(sound!=click && mix.value[DrumMix::Human]>0){
            const float depth=.01f*mix.value[DrumMix::Human];
            // Independent, repeatable stick and foot deviations. Never change the clock.
            gain*=1.f+.095f*depth*randomUnit();
            tune*=1.f+.012f*depth*randomUnit();
            offset=(.5f+.5f*randomUnit())*depth*(sound<=rightKick?.0028f:.0055f);
        }
        if(sound==closed||sound==opened){
            for(auto& v:voices)if(v.sound==closed||v.sound==opened)v.fade=choke;
        }
        auto& v=voices[next];
        next=(next+1)%int(voices.size());
        v={};
        v.sound=sound;v.length=2200;v.rate=float(48000/sr)*tune;v.vol=gain;
        v.delay=int(offset*sr);
        v.group=sound<=rightKick?DrumMix::Kick:sound==snare?DrumMix::Snare:
                   (sound==rack||sound==floorTom)?DrumMix::Toms:DrumMix::Metal;
        if(v.group!=DrumMix::Metal && mix.value[DrumMix::Punch]){
            const float amount=mix.value[DrumMix::Punch]*.01f;
            v.transient=.95f*amount;
            v.vol*=1.f-.22f*amount;
        }
        if(sound==click)return;
        const int base=kitGroup[sound],n=kitGroup[sound+1]-base;
        const int index=base+cursor[sound];
        cursor[sound]=(cursor[sound]+1)%n;
        v.start=kitFrame[index];v.length=kitFrame[index+1]-v.start;
    }
    template<class Emit>
    static void notes(int pattern,int step,int barPair,int foot,Emit hit){
        const auto& g=grooves[pattern];
        const auto mask=uint32_t(1)<<(31-step);
        const bool strong=step%4==0;
        const float pulse=strong?1.f:step%2==0?.88f:.76f;
        const bool fill=step>=28 && g.metal!=7 && (g.kick!=0xAAAAAAAAu);
        if(g.metal==7){
            if(g.cymbal&mask)hit(click,.63f,step%16==0?1.49f:1.f);
            return;
        }
        if(g.kick&mask)hit(foot?rightKick:leftKick,.89f*pulse);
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
    static int laneOf(Sound id)noexcept{
        constexpr int lane[]={Phrase::Kick,Phrase::Kick,Phrase::Snare,Phrase::Closed,Phrase::Open,
            Phrase::Ride,Phrase::Bell,Phrase::Crash,Phrase::Crash,Phrase::China,Phrase::Rack,Phrase::Floor,Phrase::Click};
        return lane[id];
    }
    static int dynamic(Sound id,int pos)noexcept{
        return id==click?(pos%16==0?3:2):(pos%4==0?3:2);
    }
    void strike(int pattern){
        Phrase custom;
        const bool changed=published[pattern].changed && published[pattern].read(custom);
        unsigned present=0;
        auto play=[&](Sound id,float gain,float tune=1.f){
            if(id<=rightKick)foot^=1;
            hit(id,gain,tune);
        };
        // Preserve the exact existing samples, accents and ordering of untouched pads.
        notes(pattern,step,barPair,foot,[&](Sound id,float gain,float tune=1.f){
            if(!changed){play(id,gain,tune);return;}
            const int lane=laneOf(id),value=custom.get(lane,step);
            present|=1u<<lane;
            if(value && !(custom.muted&(1u<<lane)) && value==dynamic(id,step))
                play(id,gain,tune);
            else if(value)present&=~(1u<<lane);
        });
        if(!changed)return;
        const Sound voicesByLane[]={foot?rightKick:leftKick,snare,rack,floorTom,closed,opened,
                                    ride,bell,step%16==0&&!barPair?crashL:crashR,china,click};
        constexpr float gains[]={.87f,.88f,.76f,.79f,.86f,.86f,.87f,.88f,.83f,.8f,.55f};
        constexpr float velocity[]={0.f,.39f,.84f,1.12f};
        for(int lane=0;lane<Phrase::lanes;++lane){
            if((present|custom.muted)&(1u<<lane))continue;
            const int value=custom.get(lane,step);
            if(value)play(voicesByLane[lane],gains[lane]*velocity[value],lane==Phrase::Click && value==3?1.49f:1.f);
        }
    }
    void publish(int pattern,const Phrase& value){
        patterns[pattern]=value;
        published[pattern].set(value,value!=factory(pattern));
    }
public:
    Drums(){for(int i=0;i<numGrooves;++i)patterns[i]=factory(i);}
    static Phrase factory(int pattern){
        pattern=std::clamp(pattern,0,numGrooves-1);
        Phrase result;
        for(int i=0;i<32;++i)notes(pattern,i,0,0,[&](Sound id,float,float=1.f){
            result.set(laneOf(id),i,dynamic(id,i));
        });
        return result;
    }
    bool edited(int pattern)const noexcept{return unsigned(pattern)<numGrooves && published[pattern].changed;}
    Phrase phrase(int pattern)const{
        std::lock_guard<std::mutex> guard(editing);
        return patterns[std::clamp(pattern,0,numGrooves-1)];
    }
    void change(int pattern,const Phrase& value){
        if(unsigned(pattern)>=numGrooves||!value.valid())return;
        std::lock_guard<std::mutex> guard(editing);
        publish(pattern,value);
    }
    DrumMix mixer()const noexcept{return DrumMix::unpack(levels.load());}
    void setMixer(DrumMix settings)noexcept{levels=settings.pack();}

    // Little-endian JUCE streams, with a checksum over the complete fixed-size record.
    template<class Stream> void write(Stream& stream)const{
        std::lock_guard<std::mutex> guard(editing);
        stream.writeInt(0x44524d31);
        std::uint32_t check=2166136261u;
        auto word=[&](std::uint64_t value){
            for(int shift:{0,32}){
                const auto part=std::uint32_t(value>>shift);
                stream.writeInt(int(part));check=(check^part)*16777619u;
            }
        };
        word(levels.load());
        for(const auto& p:patterns){
            for(auto row:p.rows)word(row);
            word(p.muted);
        }
        stream.writeInt(int(check));
    }
    template<class Stream> void restore(Stream* stream){
        Grid incoming{};
        DrumMix settings;
        auto read=[&]{
            constexpr int size=16+8*numGrooves*(Phrase::lanes+1);
            if(!stream||stream->getNumBytesRemaining()<size||stream->readInt()!=0x44524d31)return false;
            std::uint32_t check=2166136261u;
            auto word=[&]{
                std::uint64_t result=0;
                for(int shift:{0,32}){
                    const auto part=std::uint32_t(stream->readInt());
                    result|=std::uint64_t(part)<<shift;check=(check^part)*16777619u;
                }
                return result;
            };
            const auto packed=word();
            settings=DrumMix::unpack(packed);
            if(settings.pack()!=packed)return false;
            for(auto& p:incoming){
                for(auto& row:p.rows)row=word();
                const auto muted=word();
                p.muted=unsigned(muted);
                if(p.muted!=muted||!p.valid())return false;
            }
            return std::uint32_t(stream->readInt())==check;
        };
        const bool ok=read();
        std::lock_guard<std::mutex> guard(editing);
        setMixer(ok?settings:DrumMix{});
        for(int i=0;i<numGrooves;++i)publish(i,ok?incoming[i]:factory(i));
    }
    void prepare(double rate){
        sr=std::clamp(rate,8000.,384000.);choke=float(std::exp(-1./(.007*sr)));
        punchDecay=float(std::exp(-1./(.014*sr)));
        room.prepare(sr);reset();
    }
    void reset(){running=false;level=0;voices={};cursor={};foot=barPair=next=step=0;phase=0;seed=1;room.clear();}
    int position()const{return running ? ((step+31)%32) : -1;}
    void mixInto(float* l,float* r,int n,bool play,int pattern,int bpm,int volume){
        if(!play&&!running)return;
        const bool start=play&&!running;
        if(start){running=true;phase=1;step=0;}
        pattern=std::clamp(pattern,0,numGrooves-1);
        mix=mixer();
        std::array<float,5> target{};
        for(int i=0;i<4;++i)target[i]=.01f*mix.value[i];
        target[4]=.01f*mix.value[DrumMix::Room];
        if(start)smooth=target;
        bool glide=smooth!=target;
        const double tick=std::clamp(bpm,40,300)/(15.*sr);
        const float goal=play?.0066f*std::clamp(volume,0,100):0;
        const float slew=float(1./(.004*sr));
        for(int i=0;i<n;++i){
            if(play&&phase>=1.){phase-=1.;strike(pattern);step=(step+1)%32;if(!step)barPair^=1;}
            phase+=tick;
            level+=std::clamp(goal-level,-slew,slew);
            if(!play&&level<=0){reset();return;}
            if(glide){
                // Slew gain and room sends during sounding notes. A new play starts
                // directly at the recalled mix, independent of host block size.
                for(int j=0;j<5;++j)smooth[j]+=std::clamp(target[j]-smooth[j],-slew,slew);
                glide=smooth!=target;
                if(!smooth[4])room.clear();
            }
            float left=0,right=0;
            for(auto& v:voices)if(v.sound>=0){
                if(v.delay>0){--v.delay;continue;}
                const int p=int(v.pos);
                if(p+1>=v.length||v.vol<.00005f){v.sound=-1;continue;}
                if(v.sound==click){
                    const float t=v.pos/48000.f;
                    const float a=v.vol*std::sin(8733.f*t)*std::exp(-120*t);
                    left+=a;right+=a;
                }else{
                    const auto* s=riftKitBegin+2*(v.start+p);
                    const float fraction=v.pos-p;
                    float gain=v.vol;
                    if(smooth[v.group]!=1.f)gain*=smooth[v.group];
                    if(v.transient>1.e-6f){gain*=1.f+v.transient;v.transient*=punchDecay;}
                    left+=(s[0]+(s[2]-s[0])*fraction)*(gain/32768.f);
                    right+=(s[1]+(s[3]-s[1])*fraction)*(gain/32768.f);
                }
                v.pos+=v.rate;v.vol*=v.fade;
            }
            if(smooth[4])room.add(left,right,smooth[4]);
            l[i]=std::clamp(l[i]+level*(r?left:(left+right)*.5f),-.99f,.99f);
            if(r)r[i]=std::clamp(r[i]+level*right,-.99f,.99f);
        }
    }
};
}
