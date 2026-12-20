#pragma once
#include "DualCab.h"
#include "Impulse.h"
#include "Phase.h"
#include "Nam.h"
#include "Route.h"
#include "CabinetData.h"
#include "PowerCabData.h"

namespace rift {
// Only held in memory alongside the preview, including A/B slots. Never
// serialised. In particular there are no credentials or signed URLs here.
struct OnlineTone {
    int pack=0,architecture=0;
    juce::String key,title,model,creator,gear,license;
    juce::Image cover;
    bool includesCab()const{return gear.equalsIgnoreCase("amp-cab")||gear.equalsIgnoreCase("full-rig");}
    juce::int64 reference()const{return (juce::int64(pack)<<2)|architecture;}
};

// Store the original data so an offline bounce or a different machine does
// not need the user's plug-in directory, external paths or a network service.
struct RigFile {
    juce::String name;
    juce::MemoryBlock bytes;
    bool online=false;
    OnlineTone tone;
    juce::File source{}; // Local editor only. Never read or written in a DAW session.
};
struct RigSetup {
    bool dual=false,nam=false,align=false,invert=false;
    bool singleIR=false;
    int a=0,b=1; // 0..2 original cabs, 3 WAV, 4..6 extended factory cabs
    bool validSources()const{
        return a>=0&&a<=6&&b>=0&&b<=6&&(!singleIR||(!dual&&a==3));
    }
    double offsetMs=0;
    RigFile files[3]; // A, B, model
};
struct RigInfo {
    juce::String error;
    double rate=48000,modelRate=0;
    ir::Alignment alignment;
    int shift=0,latency=0;
    bool inverted=false;
};
class ExternalRig {
    struct Prepared final : ExternalPath {
        ir::DualCab<ir::Convolver> cabinetPair;
        ir::Convolver single[2];
        bool oneIR=false;
        Nam models[2];
        float model(float x,int c) noexcept override{
            return models[c].tick(x);
        }
        float cabinetSignal(float x,int c,float mic,float balance) noexcept override{
            return oneIR?single[c].tick(x):cabinetPair.tick(c,x,mic,balance);
        }
        static bool makeSlot(const RigSetup& setup,int index,double rate,ir::Kernel& dst,std::string& error){
            const int type=index?setup.b:setup.a;
            ir::Impulse wav;
            if(type==3){
                const auto& file=setup.files[index].bytes;
                if(!ir::decode(file.getData(),file.getSize(),wav,error))return false;
                // Normalise the two channels together to preserve the stereo image.
                auto power=[](const auto& ch){double e=0;for(double v:ch)e+=v*v;return e;};
                const double energy=std::max(power(wav.left),power(wav.right));
                const float multiplier=float(.45/std::sqrt(std::max(energy,1.e-24)));
                for(auto* ch:{&wav.left,&wav.right})for(auto& x:*ch)x*=multiplier;
            }else{
                wav.sampleRate=48000;
                const auto* pair=type<3?impulses+type*2:powerImpulses+(type-4)*2;
                wav.left.assign(pair[0],pair[0]+384);
                wav.right.assign(pair[1],pair[1]+384);
            }
            auto scaled=ir::resample(wav,rate);
            if(scaled.left.empty()){error="Unsupported session rate for IR.";return false;}
            dst.left=std::move(scaled.left);
            if(type==3)dst.right=std::move(scaled.right);
            else dst.ribbonL=std::move(scaled.right);
            return true;
        }
        bool build(const RigSetup& setup,RigInfo& info,std::string& error){
            if(setup.nam){
                auto& file=setup.files[2].bytes;
                for(auto& n:models)
                    if(!n.load(file.getData(),file.getSize(),info.rate,error))return false;
                info.modelRate=models[0].modelRate();
                info.latency=models[0].latencySamples();
                hasModel=true;
            }
            if(setup.singleIR){
                // No second convolution, blend, offset or phase correction in single mode.
                ir::Kernel k;
                if(!makeSlot(setup,0,info.rate,k,error))return false;
                single[0].prepare(k.left);
                single[1].prepare(k.right.empty()?k.left:k.right);
                oneIR=hasCab=true;
            }else if(setup.dual){
                ir::Kernel a,b;
                if(!makeSlot(setup,0,info.rate,a,error)||!makeSlot(setup,1,info.rate,b,error))return false;
                if(setup.align)info.alignment=ir::align(a.left,b.left,info.rate);
                const int limit=int(.02*info.rate);
                info.shift=std::clamp(info.alignment.shiftB+int(std::lround(.001*setup.offsetMs*info.rate)),-limit,limit);
                info.inverted=setup.invert!=info.alignment.invertB;
                auto adjust=[](ir::Kernel& k,int delay,bool invert){
                    ir::apply(k.left,k.right,delay,invert);
                    ir::apply(k.ribbonL,k.ribbonR,delay,invert);
                };
                adjust(a,std::max(0,-info.shift),false);
                adjust(b,std::max(0,info.shift),info.inverted);
                cabinetPair.prepare(a,b,info.rate);
                hasCab=true;
            }
            return true;
        }
    };
    mutable juce::CriticalSection lock;
    RigSetup settings;
    RigInfo info;
    std::unique_ptr<Prepared> active,retired;
    std::atomic<Prepared*> published{nullptr},reading{nullptr};
    void publish(std::unique_ptr<Prepared> next){
        published.store(next.get());
        // Single audio reader. Reclamation and object destruction are always
        // performed by the configuration thread, never by processBlock.
        auto* used=reading.load();
        if(retired.get()!=used)retired.reset();
        if(active&&active.get()==used)retired=std::move(active);
        active=std::move(next);
        latency.store(info.latency);
        ++revision;
    }
    bool rebuild(const RigSetup& next,double rate,bool replaceOnError){
        std::string message;
        auto prepared=std::make_unique<Prepared>();
        RigInfo result;result.rate=rate;
        if(!prepared->build(next,result,message)){
            if(!replaceOnError){info.error=juce::String(message);++revision;return false;}
            settings=next;
            info={};info.rate=rate;info.error=juce::String(message);
            publish(nullptr);return false;
        }
        info=result;settings=next;
        publish(std::move(prepared));return true;
    }
public:
    static constexpr int limitIR=4*1024*1024,limitNam=8*1024*1024;
    std::atomic<int> latency{0},revision{0};
    ExternalPath* acquire()noexcept{
        Prepared* ptr;
        do{ptr=published.load();reading.store(ptr);}while(published.load()!=ptr);
        return ptr;
    }
    void release()noexcept{reading.store(nullptr);}
    RigSetup setup()const{juce::ScopedLock guard(lock);return settings;}
    OnlineTone currentTone()const{
        juce::ScopedLock guard(lock);
        return settings.nam&&settings.files[2].online&&active&&active->hasModel
            ?settings.files[2].tone:OnlineTone{};
    }
    RigInfo status()const{juce::ScopedLock guard(lock);return info;}
    void prepare(double rate){
        juce::ScopedLock guard(lock);
        auto copy=settings;
        rebuild(copy,std::clamp(rate,8000.,384000.),true);
    }
    bool configure(const RigSetup& next){
        juce::ScopedLock guard(lock);
        if(!next.validSources()||
           !std::isfinite(next.offsetMs)||std::abs(next.offsetMs)>20)return false;
        return rebuild(next,info.rate,false);
    }
    void write(juce::MemoryOutputStream& out)const{
        juce::ScopedLock guard(lock);
        // Preserve the original wire layout and all pre-existing cab IDs.
        out.writeInt(settings.a|(settings.singleIR?0x100:0));out.writeInt(settings.b);
        out.writeBool(settings.dual);out.writeBool(settings.nam&&!settings.files[2].online);
        out.writeBool(settings.align);out.writeBool(settings.invert);
        out.writeDouble(settings.offsetMs);
        for(auto& f:settings.files){
            // Online previews belong to the authenticated user. Never include
            // captures or their metadata in a transferable project.
            if(f.online){out.writeString({});out.writeInt(0);continue;}
            out.writeString(f.name.substring(0,240));
            out.writeInt(int(f.bytes.getSize()));
            if(f.bytes.getSize())out.write(f.bytes.getData(),f.bytes.getSize());
        }
    }
    void restore(juce::MemoryInputStream* stream){
        juce::ScopedLock guard(lock);
        RigSetup s;
        auto read=[&]{
            if(!stream||stream->getNumBytesRemaining()<20)return false;
            auto& in=*stream;
            int first=in.readInt();s.a=first&~0x100;s.singleIR=(first&0x100)!=0;s.b=in.readInt();
            s.dual=in.readBool();s.nam=in.readBool();s.align=in.readBool();s.invert=in.readBool();
            s.offsetMs=in.readDouble();
            if(!s.validSources()||!std::isfinite(s.offsetMs)||std::abs(s.offsetMs)>20)return false;
            for(int i=0;i<3;i++){
                if(in.getNumBytesRemaining()<5)return false;
                const auto* start=static_cast<const char*>(in.getData())+in.getPosition();
                auto end=std::memchr(start,0,std::min<size_t>(1024,size_t(in.getNumBytesRemaining()-4)));
                if(!end)return false;
                s.files[i].name=in.readString().substring(0,240);
                int n=in.readInt();
                if(n<0||n>(i==2?limitNam:limitIR)||in.getNumBytesRemaining()<n)return false;
                if(n)in.readIntoMemoryBlock(s.files[i].bytes,n);
            }
            return true;
        };
        bool ok=read();
        rebuild(ok?s:RigSetup{},info.rate,true);
    }
};
}
