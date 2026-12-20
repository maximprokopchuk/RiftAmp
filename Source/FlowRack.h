#pragma once
#include "Flow.h"
#include "ExternalRig.h"
#include <memory>

namespace rift {
// Latencies are relative to the beginning of each arm. Accumulate serial
// delays, take the longer arm at a join and pad only the shorter arm.
// Deliberate musical delays, modulation, IR pre-delay etc. are not PDC.
struct FlowTiming {
    int total=0;
    int pad[Flow::maxSplits]{}; // positive means delay upper, negative delay lower
    FlowTiming(const Flow& f,const std::array<int,Flow::maxBanks>& delays){
        int before[Flow::maxSplits]{},top[Flow::maxSplits]{};
        for(int i=0;i<f.count;++i){
            auto& n=f.nodes[i];const int s=n.slot;
            switch(n.kind){
                case FlowNode::Split:before[s]=total;total=0;break;
                case FlowNode::Divider:top[s]=total;total=0;break;
                case FlowNode::Mix:pad[s]=total-top[s];total=before[s]+std::max(total,top[s]);break;
                case FlowNode::Native:
                    if(n.enabled&&n.external&&n.block==Route::Amplifier)total+=delays[s];
                    break;
                default:break;
            }
        }
    }
};

class FlowRack {
    using N=FlowNode;
    static constexpr int span=64;
    struct Buffer {
        float l[span]{},r[span]{};
        void copy(const Buffer& from,int n){
            std::copy_n(from.l,n,l);std::copy_n(from.r,n,r);
        }
    };
    struct Junction {
        Buffer base,upper;
        // A NAM converter reports at most 2*ceil(12*384000/8000) samples.
        static constexpr int limit=8192;
        float line[2][limit]{};
        int pos=0,filled=0,offset=0;
        std::array<float,4> levels{};
        bool cold=true;
        void clear(){pos=filled=offset=0;cold=true;}
        void mix(Buffer& lower,int n,const FlowMix& m,int delay,bool stereo,float smooth){
            if(offset!=delay){pos=filled=0;offset=delay;}
            int frames=std::min(limit,std::abs(delay));
            const float amount=m.solo==1?0.f:m.solo==2?1.f:m.blend*.01f;
            const float a=lin(m.levelA)*(m.invertA?-1.f:1.f)*(1-amount);
            const float b=lin(m.levelB)*(m.invertB?-1.f:1.f)*amount;
            const float x=stereo?m.panA*.01f:0.f,y=stereo?m.panB*.01f:0.f;
            const std::array<float,4> goals={a*(1-std::max(0.f,x)),a*(1+std::min(0.f,x)),
                                              b*(1-std::max(0.f,y)),b*(1+std::min(0.f,y))};
            if(cold){cold=false;levels=goals;}
            for(int i=0;i<n;++i){
                if(frames){
                    auto& side=delay>0?upper:lower;
                    auto shift=[&](int ch,float& value){
                        const float z=filled<frames?0.f:line[ch][pos];
                        line[ch][pos]=value;value=z;
                    };
                    shift(0,side.l[i]);shift(1,side.r[i]);
                    filled=std::min(filled+1,frames);
                    if(++pos>=frames)pos=0;
                }
                for(int k=0;k<4;k++)levels[k]+=smooth*(goals[k]-levels[k]);
                lower.l[i]=levels[0]*upper.l[i]+levels[2]*lower.l[i];
                lower.r[i]=levels[1]*upper.r[i]+levels[3]*lower.r[i];
            }
        }
    };
    struct Sources : ExternalPath {
        ExternalPath* ptr=nullptr;
        float model(float x,int c)noexcept override{return ptr->model(x,c);}
        float cabinetSignal(float x,int c,float mic,float balance)noexcept override{
            return ptr->cabinetSignal(x,c,mic,balance);
        }
    };
    struct Runtime {
        std::array<Engine,Flow::maxBanks> banks;
        std::array<pedals::Unit,Flow::maxPedals> units;
        std::array<Junction,Flow::maxSplits> joins;
        float smooth=0;
        unsigned applied=0;
        explicit Runtime(double rate){
            smooth=float(1-std::exp(-1./(.004*rate)));
            for(auto& e:banks)e.prepare(rate);
            for(auto& u:units){u.prepare(float(rate));u.reserveFor(Pedal::PingPong);}
        }
        void discard(){
            for(auto& e:banks)e.discardTails();
            for(auto& u:units)u.reset();
            for(auto& j:joins)j.clear();
        }
    };
    // Only the configuration thread creates buffers. Snapshots have no owning
    // pointers. The single audio reader pins its slot for the callback.
    struct Snapshot {Flow f;unsigned topology=0;};
    std::array<Snapshot,3> slots;
    mutable std::mutex guard;
    std::atomic<int> current{-1},reading{-1};
    std::unique_ptr<Runtime> runtime;
    std::atomic<Runtime*> ready{nullptr};
    double sr=0;
    unsigned serial=0;
    static bool sameLayout(const Flow& a,const Flow& b){
        if(a.count!=b.count)return false;
        for(int i=0;i<a.count;i++){
            const auto& x=a.nodes[i];const auto& y=b.nodes[i];
            if(x.kind!=y.kind||x.slot!=y.slot||x.block!=y.block||x.external!=y.external||
               x.enabled!=y.enabled||x.pedal.type!=y.pedal.type)return false;
        }
        return true;
    }
    void allocate(){
        if(sr&&!runtime){
            runtime=std::make_unique<Runtime>(sr);
            ready.store(runtime.get());
        }
    }
public:
    std::atomic<unsigned> revision{0};
    std::array<ExternalRig,Flow::maxBanks-1> extra;
    std::atomic<int> cost{0};
    bool active()const{return current.load()>=0;}
    void clear()noexcept{current.store(-1);++revision;}
    void prepare(double rate){
        std::lock_guard<std::mutex> lock(guard);
        sr=std::clamp(rate,8000.,384000.);
        ready.store(nullptr);runtime.reset();
        if(active())allocate();
        for(auto& item:extra)item.prepare(sr);
    }
    void discardTails()noexcept{if(auto* rt=ready.load())rt->discard();}
    Flow snapshot()const{
        std::lock_guard<std::mutex> lock(guard);
        int i=current.load();return i<0?Flow{}:slots[i].f;
    }
    bool set(const Flow& f,bool fresh=false){
        if(!f.valid())return false;
        if(!f.active){clear();return true;}
        std::lock_guard<std::mutex> lock(guard);
        allocate();
        int old=current.load(),busy=reading.load(),dest=0;
        while(dest==old||dest==busy)++dest;
        if(fresh||old<0||!sameLayout(f,slots[old].f))++serial;
        slots[dest]={f,serial};
        current.store(dest);++revision;return true;
    }
    std::array<int,Flow::maxBanks> delays(const ExternalRig& primary)const{
        std::array<int,Flow::maxBanks> result{};result[0]=primary.latency.load();
        for(int i=1;i<Flow::maxBanks;i++)result[i]=extra[i-1].latency.load();
        return result;
    }
    int latency(const ExternalRig& primary)const{return FlowTiming(snapshot(),delays(primary)).total;}
    unsigned process(ExternalRig& primary,float* l,float* r,int num,bool mono,const Values& host,
                     int head,const PowerSettings& powerStage,int quality,bool low,bool focused,bool modern,
                     bool strike,float trim,float expression,float balance)noexcept{
        int pin;
        do{pin=current.load();reading.store(pin);}while(pin!=current.load());
        auto* rt=ready.load();
        if(pin<0||!rt){reading.store(-1);return 0;}
        auto& snapshot=slots[pin];
        const Flow& f=snapshot.f;
        const auto topology=snapshot.topology;
        if(rt->applied!=topology){rt->discard();rt->applied=topology;}
        if(host[power]<.5f){rt->discard();reading.store(-1);return topology;}
        Sources external[Flow::maxBanks];
        FlowTiming timing(f,delays(primary));
        bool used[Flow::maxBanks]{true},paired[Flow::maxBanks]{};
        Values values[Flow::maxBanks];
        for(int s=0;s<Flow::maxBanks;++s){
            values[s]=s?f.banks[s].values:host;
            values[s][power]=1;
            for(int p:ParallelState::effectSwitch)if(p>=0)values[s][p]=0;
            external[s].ptr=(s?extra[s-1]:primary).acquire();
        }
        int activeNodes=0;
        bool run[Flow::maxNodes]{};
        for(int i=0;i<f.count;i++){
            const auto& n=f.nodes[i];const int s=n.slot;
            if(!n.unit())continue;
            run[i]=n.enabled;
            if(n.kind==N::Native){
                auto& source=external[s];
                const int sw=ParallelState::effectSwitch[n.block];
                if(sw>=0&&!s)run[i]=host[sw]>.5f;
                if(n.external){
                    if(n.block==Route::Amplifier){
                        source.hasModel=source.ptr&&source.ptr->hasModel;
                        run[i]&=source.hasModel;
                    }else{
                        source.hasCab=source.ptr&&source.ptr->hasCab;
                        run[i]&=source.hasCab;
                    }
                }
                if(run[i]){
                    used[s]=true;
                    if(sw>=0)values[s][sw]=1;
                }
            }
            if(run[i])++activeNodes;
        }
        // Only a contiguous fuzz/drive pair can share the oversampled
        // amplifier. A pedal later in the sequence or across a fork is separate.
        for(int i=1;i<f.count;++i){
            const auto& n=f.nodes[i];const int s=n.slot;
            if(!run[i]||n.kind!=N::Native||n.block!=Route::Amplifier||n.external)continue;
            auto adjacent=[&](int j,int block){
                return j>=0&&f.nodes[j].kind==N::Native&&f.nodes[j].slot==s&&f.nodes[j].block==block;
            };
            const bool driveHere=adjacent(i-1,Route::Drive);
            const bool fuzzHere=adjacent(i-1-int(driveHere),Route::Fuzz);
            paired[s]=(driveHere||!values[s][boost])&&(fuzzHere||!values[s][fuzz]);
        }
        cost.store(activeNodes,std::memory_order_relaxed);
        for(int s=0;s<Flow::maxBanks;s++)if(used[s]){
            auto& e=rt->banks[s];
            auto settings=s?PowerSettings{}:powerStage;
            if(s)settings.voice=f.voices[s];
            if(singleChannel(s?f.banks[s].head:head))values[s][channel]=2;
            e.setPower(settings);e.setQuality(quality);e.setLowTune(low);
            e.setHead(s?f.banks[s].head:head);e.setFocused(focused);e.setModern(modern);e.setStrike(strike);
        }
        Buffer audio;
        for(int start=0;start<num;start+=span){
            const int n=std::min(span,num-start);
            for(int s=0;s<Flow::maxBanks;s++)if(used[s])
                rt->banks[s].beginSpan(values[s],n,trim,&external[s],balance,paired[s]);
            for(int i=0;i<n;i++){
                auto clean=[](float x){return std::isfinite(x)?std::clamp(x,-16.f,16.f):0.f;};
                audio.l[i]=clean(l[start+i]);audio.r[i]=mono||!r?audio.l[i]:clean(r[start+i]);
            }
            auto& io=rt->banks[0];io.enterSpan(audio.l,audio.r,n);
            for(int i=0;i<f.count;i++){
                const auto& node=f.nodes[i];const int s=node.slot;
                switch(node.kind){
                    case N::Native:if(run[i])rt->banks[s].renderNode(node.block,audio.l,audio.r,n);break;
                    case N::PedalFX:if(run[i])rt->units[s].run(node.pedal,audio.l,audio.r,n,expression);break;
                    case N::Split:rt->joins[s].base.copy(audio,n);break;
                    case N::Divider:
                        rt->joins[s].upper.copy(audio,n);audio.copy(rt->joins[s].base,n);break;
                    case N::Mix:rt->joins[s].mix(audio,n,f.mixers[s],timing.pad[s],r!=nullptr,rt->smooth);break;
                }
            }
            for(int i=0;i<n;i++){
                if(r){l[start+i]=io.leaveSpan(audio.l[i]);r[start+i]=io.leaveSpan(audio.r[i]);}
                else l[start+i]=io.leaveSpan(.5f*(audio.l[i]+audio.r[i]));
            }
        }
        for(auto& rig:extra)rig.release();
        primary.release();reading.store(-1);return topology;
    }
};
}
