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
}
