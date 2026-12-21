#pragma once
#include "Engine.h"
#include "Factory.h"
#include <atomic>
#include <mutex>

namespace rift {
// Lane A belongs to the existing host parameters. Lane B is an independent,
// project-local native amp and effect chain fed by the same dry guitar.
struct ParallelState {
    bool on=false,invert=false;
    int solo=0; // 0 mix, 1 A, 2 B
    float blend=50,panA=0,panB=0;
    int head=int(Head::Forge);
    Values values=factory::tone(7);
    Route route{Route::standard,0,true};
    static constexpr int effectSwitch[]={-1,-1,oct,phaser,fuzz,boost,-1,cabinet,eq,chorus,delay,reverb};
    bool active(int id)const noexcept{
        if(id<0||id>=12)return false;
        int i=effectSwitch[id];
        return i>=0?values[i]>.5f:!(route.skipped&(1<<id));
    }
    void toggle(int id)noexcept{
        if(id<0||id>=12)return;
        int i=effectSwitch[id];
        if(i>=0)values[i]=active(id)?0.f:1.f;
        else route.skipped^=1<<id;
    }
    bool valid()const noexcept{
        if(!route.valid()||!route.advanced||head<0||head>=headCount||solo<0||solo>2)return false;
        if(!(blend>=0&&blend<=100&&std::abs(panA)<=100&&std::abs(panB)<=100))return false;
        for(int i=0;i<rift::count;i++){
            const float x=values[i];
            if(!(x>=spec[i].lo&&x<=spec[i].hi))return false;
            if((i==channel||i==cabType||spec[i].step==1.f)&&x!=std::floor(x))return false;
        }
        return values[power]==1.f;
    }
};

class ParallelRig {
    // One writer at a time, one audio reader. The callback never waits for a
    // writer and retains its previous snapshot if the publication raced it.
    mutable std::mutex writers;
    // Only slots 0..2 are writable. Slot 3 is the permanent empty preset
    // path, so a host program change needs neither a lock nor a new bank.
    static constexpr int offSlot=3;
    std::array<ParallelState,offSlot+1> slots{};
    std::atomic<int> current{0},reading{-1};
    std::atomic<bool> engaged{false};
    ParallelState requested,playing;
    void readAudioState() noexcept{
        const int index=current.load();
        reading.store(index);
        if(current.load()==index)requested=slots[index];
        reading.store(-1);
    }
    // Transient pre-mix peaks. Metering has no impact on the saved state or
    // sample stream and the extra scan of the serial path runs only on demand.
    std::atomic<int> meterReaders{0};
    std::atomic<float> peaks[2]{{0.f},{0.f}};
    void publishPeak(int lane,float peak)noexcept{
        if(peak>peaks[lane].load(std::memory_order_relaxed))
            peaks[lane].store(peak,std::memory_order_relaxed);
    }
    Engine other;
    static constexpr int chunk=256,history=2048;
    std::array<std::array<float,history>,2> delayed{};
    int cursor=0,lastDelay=0,nextDelay=0,delayFade=0;
    int ramp=0,rampLength=0,drain=0,flushLength=0;
    bool first=true,started=false,wasConnected=false;
    using Gains=std::array<float,4>;
    static constexpr Gains onlyA{1,1,0,0};
    Gains gainNow=onlyA,goal=onlyA;
    static Gains gains(const ParallelState& p,bool stereo)noexcept{
        const float amount=p.solo==1?0.f:p.solo==2?1.f:p.blend*.01f;
        const float a=1.f-amount,b=p.invert?-amount:amount;
        const float x=stereo?p.panA*.01f:0.f,y=stereo?p.panB*.01f:0.f;
        // Linear balance preserves unity for matching paths and duplicates no
        // signal across channels. Panning is intentionally inert on a mono bus.
        return {a*(1-std::max(x,0.f)),a*(1+std::min(x,0.f)),
                b*(1-std::max(y,0.f)),b*(1+std::min(y,0.f))};
    }
    void target(const Gains& next)noexcept{
        if(first){gainNow=goal=next;ramp=0;first=false;}
        else if(goal!=next){goal=next;ramp=rampLength;}
    }
    void advance()noexcept{
        if(!ramp)return;
        if(--ramp==0){gainNow=goal;return;}
        for(int i=0;i<4;i++)gainNow[i]+=(goal[i]-gainNow[i])/float(ramp+1);
    }
    bool needsSwitch()const noexcept{
        return requested.route.order!=playing.route.order||requested.route.skipped!=playing.route.skipped||
               requested.values[channel]!=playing.values[channel]||
               requested.values[cabType]!=playing.values[cabType]||
               requested.values[transpose]!=playing.values[transpose];
    }
    float align(float x,int ch)noexcept{
        auto& line=delayed[ch];
        line[cursor]=x;
        const float b=line[(cursor+history-nextDelay)%history];
        if(!delayFade)return b;
        const float a=line[(cursor+history-lastDelay)%history];
        return b+(a-b)*float(delayFade)/rampLength;
    }
public:
    void discardTails() noexcept {
        other.discardTails();
        if(lastDelay||nextDelay)delayed={};
    }
    void watchMeters(bool start)noexcept{
        meterReaders.fetch_add(start?1:-1,std::memory_order_relaxed);
    }
    float takePeak(int lane)noexcept{
        return peaks[lane==1].exchange(0,std::memory_order_relaxed);
    }
    void clearForProgram() noexcept {current.store(offSlot);engaged.store(false);}
    bool enabled()const noexcept{return engaged.load();}
    ParallelState settings()const{
        const std::lock_guard<std::mutex> guard(writers);
        return slots[current.load()];
    }
    bool configure(const ParallelState& s){
        if(!s.valid())return false;
        const std::lock_guard<std::mutex> guard(writers);
        const int busy=reading.load(),now=current.load();
        int dest=0;
        while(dest==busy||dest==now)++dest;
        slots[dest]=s;
        current.store(dest);
        engaged.store(s.on);
        return true;
    }
    void prepare(double rate){
        if(!std::isfinite(rate))rate=48000;
        rate=std::clamp(rate,8000.,384000.);
        other.prepare(rate);
        rampLength=int(std::round(rate*.006));
        flushLength=int(rate*2.5);
        delayed={};cursor=lastDelay=nextDelay=delayFade=0;
        ramp=drain=0;started=wasConnected=false;first=true;
        gainNow=goal=onlyA;
        readAudioState();playing=requested;
    }
    void process(Engine& primary,float* left,float* right,int frames,const Values& a,bool monoIn,
                 float trimDb,int quality,bool lowTune,int latency,bool advanced)noexcept{
        if(!left||frames<=0)return;
        readAudioState();
        // Fail closed to lane A for impossible host latency rather than mixing
        // an unaligned B. The ring covers NAM's supported resampler ratios.
        const bool useB=rampLength&&advanced&&requested.on&&a[power]>.5f&&latency>=0&&latency<history;
        // A lane can be reconnected before the silent drain completes.
        // Leave Solo and Mix alone. Only a new connection starts fresh.
        if(useB&&!wasConnected&&!first)discardTails();
        wasConnected=useB;
        const bool meter=meterReaders.load(std::memory_order_relaxed)>0;
        float peakA=0,peakB=0;
        if(!useB&&!started){
            primary.process(left,right,frames,a,monoIn,trimDb);
            if(meter){
                for(int i=0;i<frames;++i){
                    peakA=std::max(peakA,std::abs(left[i]));
                    if(right)peakA=std::max(peakA,std::abs(right[i]));
                }
                publishPeak(0,peakA);
            }
            first=false;
            return;
        }
        if(useB){
            if(!started){lastDelay=nextDelay=latency;delayFade=0;playing=requested;}
            started=true;
            // Drain the B feedback paths with silence after disengaging so
            // re-enabling does not replay a frozen echo or reverb tail.
            drain=flushLength;
            if(latency!=nextDelay&&!delayFade){
                lastDelay=nextDelay;nextDelay=latency;delayFade=rampLength;
            }
        }
        other.setModern(primary.modern());
        other.setFocused(primary.isFocused());
        other.setQuality(quality);other.setLowTune(lowTune);
        float bL[chunk],bR[chunk];
        for(int pos=0;pos<frames;pos+=chunk){
            const int n=std::min(chunk,frames-pos);
            auto* l=left+pos;
            auto* r=right?right+pos:nullptr;
            const bool moving=useB&&needsSwitch()&&(gainNow[2]!=0||gainNow[3]!=0);
            auto wanted=useB?gains(requested,right!=nullptr):onlyA;
            if(moving){wanted[2]=wanted[3]=0;}
            else if(useB)playing=requested;
            target(wanted);
            bool audible=useB||ramp>0;
            if(audible){
                std::copy_n(l,n,bL);
                if(r&&!monoIn)std::copy_n(r,n,bR);
            }else{
                // Shorten the invisible tail. Two seconds cover the maximum
                // 1.2 second echo and the shortened reverb, including ramps.
                playing.values[feedback]=0;
                playing.values[decay]=spec[decay].lo;
                playing.route={Route::standard,0,true};
                std::fill_n(bL,n,0.f);
                if(r&&!monoIn)std::fill_n(bR,n,0.f);
            }
            primary.process(l,r,n,a,monoIn,trimDb);
            other.setHead(playing.head);other.setRoute(playing.route,nullptr,0);
            other.process(bL,r?bR:nullptr,n,playing.values,monoIn,trimDb);
            for(int i=0;i<n;++i){
                const float y=align(bL[i],0),z=r?align(bR[i],1):0;
                cursor=(cursor+1)%history;
                if(delayFade)--delayFade;
                advance();
                if(meter){
                    peakA=std::max(peakA,std::abs(l[i]));
                    if(r)peakA=std::max(peakA,std::abs(r[i]));
                    if(useB)peakB=std::max(peakB,std::max(std::abs(y),std::abs(z)));
                }
                if(gainNow!=onlyA){
                    l[i]=l[i]*gainNow[0]+y*gainNow[2];
                    if(r)r[i]=r[i]*gainNow[1]+z*gainNow[3];
                }
            }
        }
        if(meter){publishPeak(0,peakA);publishPeak(1,peakB);}
        if(!useB){
            drain=std::max(0,drain-frames);
            if(!drain)started=false;
        }
    }

    // Framed and versioned so independent state extensions can follow this one.
    // The stream methods match JUCE MemoryInputStream / MemoryOutputStream.
    static constexpr int marker=0x50524131; // PRA1
    static constexpr int bytes=32+4*rift::count;
    template<class Writer> void write(Writer& out)const{
        const auto s=settings();
        out.writeInt(marker);out.writeInt(bytes);
        out.writeInt(int(s.on)|(int(s.invert)<<1)|(s.solo<<2));
        out.writeFloat(s.blend);out.writeFloat(s.panA);out.writeFloat(s.panB);
        out.writeInt(s.head);out.writeInt64(static_cast<std::int64_t>(s.route.pack()));
        out.writeInt(rift::count);
        for(float x:s.values)out.writeFloat(x);
    }
    template<class Reader> static bool decode(Reader* stream,ParallelState& s){
        const auto parse=[&]{
            if(!stream||stream->getNumBytesRemaining()<8)return false;
            auto& in=*stream;
            const auto start=in.getPosition();
            if(in.readInt()!=marker){in.setPosition(start);return false;}
            const int size=in.readInt();
            if(size<32||in.getNumBytesRemaining()<size)return false;
            const auto end=in.getPosition()+size;
            const int flags=in.readInt();
            s.on=(flags&1)!=0;s.invert=(flags&2)!=0;s.solo=flags>>2;
            s.blend=in.readFloat();s.panA=in.readFloat();s.panB=in.readFloat();
            s.head=in.readInt();
            const auto bits=static_cast<std::uint64_t>(in.readInt64());
            s.route=Route::unpack(bits);
            int items=in.readInt();
            if(items<0||items>rift::count||size!=32+4*items){in.setPosition(end);return false;}
            for(int i=0;i<items;i++)s.values[i]=in.readFloat();
            return s.route.pack()==bits&&s.valid();
        };
        return parse();
    }
    template<class Reader> void restore(Reader* stream){
        ParallelState s;
        bool ok=decode(stream,s);
        configure(ok?s:ParallelState{});
    }
};
}
