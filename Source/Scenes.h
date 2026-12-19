#pragma once
#include "Library.h"
namespace rift {
// Scene snapshots never include their parent bank, external files or hardware.
// Data is immutable after publication. Only the editor and state methods copy banks.
class Scenes {
    mutable juce::CriticalSection lock;
    using Bank=std::array<juce::var,4>;
    Bank sounds{};
    std::atomic<int> active{-1};
    static constexpr int tag=0x53434e31;
public:
    static bool valid(const juce::var& data){
        if(!data.hasProperty("scenes"))return !data.hasProperty("activeScene");
        auto* bank=data["scenes"].getArray();
        if(!bank||bank->size()!=4||!data["activeScene"].isInt())return false;
        int idx=data["activeScene"];
        if(idx<-1||idx>=4)return false;
        for(int i=0;i<4;i++){
            const auto& item=bank->getReference(i);
            if(item.isVoid()){if(i==idx)return false;continue;}
            if(!Library::valid(item)||item.hasProperty("scenes")||item.hasProperty("activeScene"))return false;
        }
        return true;
    }
    void attach(juce::var& parent)const{
        juce::ScopedLock guard(lock);
        juce::Array<juce::var> list;
        bool any=false;
        for(auto& tone:sounds){list.add(tone);any|=tone.isObject();}
        if(!any)return;
        parent.getDynamicObject()->setProperty("scenes",list);
        parent.getDynamicObject()->setProperty("activeScene",active.load());
    }
    void replace(const juce::var& data){
        Bank next{};
        int idx=-1;
        if(valid(data)&&data.hasProperty("scenes")){
            auto* items=data["scenes"].getArray();
            for(int i=0;i<4;++i)next[i]=items->getReference(i).clone();
            idx=int(data["activeScene"]);
        }
        juce::ScopedLock guard(lock);sounds=std::move(next);active=idx;
    }
    int current()const{juce::ScopedLock guard(lock);return active;}
    juce::var read(int index)const{
        juce::ScopedLock guard(lock);
        return juce::isPositiveAndBelow(index,4)?sounds[index]:juce::var{};
    }
    void select(int idx){
        if(idx==-1){active=-1;return;}
        juce::ScopedLock guard(lock);
        active=juce::isPositiveAndBelow(idx,4)&&sounds[idx].isObject()?idx:-1;
    }
    bool store(int idx,const juce::var& value){
        if(!juce::isPositiveAndBelow(idx,4)||(!value.isVoid()&&(!Library::valid(value)||value.hasProperty("scenes"))))return false;
        juce::ScopedLock guard(lock);
        sounds[idx]=value;
        if(value.isObject())active=idx;
        else if(idx==active)active=-1;
        return true;
    }
    void write(juce::MemoryOutputStream& out)const{
        juce::var data(new juce::DynamicObject);
        attach(data);
        const auto text=juce::JSON::toString(data,true,17);
        out.writeInt(tag);out.writeInt(int(text.getNumBytesAsUTF8()));out.write(text.toRawUTF8(),text.getNumBytesAsUTF8());
    }
    void restore(juce::MemoryInputStream* stream){
        if(stream&&stream->getNumBytesRemaining()>=8&&stream->readInt()==tag){
            int n=stream->readInt();
            if(n>=2&&n<=65536&&stream->getNumBytesRemaining()>=n){
                juce::MemoryBlock bytes;stream->readIntoMemoryBlock(bytes,n);
                auto* raw=static_cast<const char*>(bytes.getData());
                if(juce::CharPointer_UTF8::isValidString(raw,n))replace(juce::JSON::parse(juce::String::fromUTF8(raw,n)));else replace({});
                return;
            }
        }
        replace({});
    }
};

// Compare only audible guitar. Match the louder tone to the quieter one.
// Keep changing dynamics intact, limit the correction, and never raise a peak.
class CompareLevels {
    std::atomic<int> request{0};
    std::atomic<bool> enabled{false};
    std::atomic<float> shown[2]{{-100},{-100}},correction{0};
    double sr=48000,energy=0,estimate[2]{-100,-100};
    float gain=1.f,target=1.f,slew=1.f;
    int side=0,window=2400,used=0,blocks[2]{},version=0;
    void clear(){
        for(int i=0;i<2;++i){blocks[i]=0;estimate[i]=-100;shown[i]=-100;}
        target=1.f;used=0;energy=0;
    }
public:
    bool on()const{return enabled.load();}
    void arm(bool value){enabled=value;request.fetch_add(2);}
    void switchSide(bool b){auto v=request.load();request.store(((v+2)&~1)|int(b));}
    void restart(){request.fetch_add(4);}
    float meter(int i)const{return shown[i].load();}
    float trim()const{return correction.load();}
    void prepare(double rate){
        sr=std::clamp(rate,8000.,384000.);window=int(sr/20.);
        slew=float(1.-std::exp(-1./(.035*sr)));
        clear();gain=1;correction=0;version=request.load();side=version&1;
    }
    void process(float* l,float* r,int n,bool power)noexcept{
        const int change=request.load();
        const bool active=enabled.load();
        if(change!=version){
            int next=change&1;
            if(next==side||!active)clear();
            else{used=0;energy=0;}
            version=change;side=next;
            target=blocks[0]>=6&&blocks[1]>=6?float(std::pow(10.,.05*std::clamp(estimate[1-side]-estimate[side],-12.,0.))):1.f;
        }
        if(!power){gain=1;correction=0;return;}
        if(!active&&gain==1.f)return;
        if(!active)target=1.f;
        for(int i=0;i<n;++i){
            if(active){
                const double a=l[i],b=r?r[i]:a;
                energy+=.5*(a*a+b*b);
                if(++used>=window){
                    const double db=10*std::log10(std::max(energy/used,1.e-12));
                    used=0;energy=0;
                    if(db>-55&&std::isfinite(db)){
                        auto& estimateDb=estimate[side];
                        blocks[side]=std::min(blocks[side]+1,20);
                        estimateDb+= (db-estimateDb)/blocks[side];
                        shown[side]=float(estimateDb);
                        if(blocks[0]>=6&&blocks[1]>=6)
                            target=float(std::pow(10.,.05*std::clamp(estimate[1-side]-estimateDb,-12.,0.)));
                    }
                }
            }
            gain+=slew*(target-gain);
            if(std::abs(target-gain)<.00015f)gain=target;
            l[i]*=gain;
            if(r)r[i]*=gain;
        }
        correction=float(20.*std::log10(gain));
    }
};
}
