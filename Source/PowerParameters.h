#pragma once
#include "Power.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace rift {
// A separate trailing state block keeps all the 0.16 IDs and byte offsets.
class StudioParameters {
public:
    enum Index{MicA,MicB,Early,Size,Ambience,Damping,Grid,Supply,Recovery,Iron,Count};
    static constexpr int signature=0x53545531; // STU1
    static constexpr int stateBytes=8+4*Count;
    static constexpr const char* labels[Count]={
        "Mic A","Mic B","Early reflections","Room size","Ambience","Damping",
        "Grid drive","Supply drop","Recovery","Transformer"};
    static constexpr const char* units[Count]={"","","%","m","%","%","%","%","ms","%"};
    std::array<juce::RangedAudioParameter*,Count> values{};
    void attach(juce::AudioProcessor& owner,juce::String suffix={}){
        using namespace juce;
        static constexpr const char* keys[Count]={
            "micTypeA","micTypeB","roomEarly","roomSize","roomAmbience","roomDamping",
            "gridDrive","supplyDrop","supplyRecovery","transformer"};
        static constexpr float defaults[Count]={0,1,0,5,0,45,0,0,90,0};
        for(int i=0;i<Count;++i){
            ParameterID id(String(keys[i])+suffix,9);
            const auto title=String(labels[i])+(suffix.isEmpty()?String():" "+suffix);
            if(i<=MicB){
                values[i]=new AudioParameterChoice(id,title,StringArray(StudioSettings::mics,4),i);
            }else{
                auto range=i==Size?NormalisableRange<float>(2,14,.1f):
                           i==Recovery?NormalisableRange<float>(20,300,1):NormalisableRange<float>(0,100,1);
                values[i]=new AudioParameterFloat(id,title,range,defaults[i],
                                     AudioParameterFloatAttributes().withLabel(units[i]));
            }
            owner.addParameter(values[i]);
        }
    }
    float read(int i)const noexcept {return values[i]->convertFrom0to1(values[i]->getValue());}
    StudioSettings snapshot()const noexcept {
        if(!values[0])return {};
        return {int(read(MicA)),int(read(MicB)),read(Early),read(Size),read(Ambience),read(Damping),
                read(Grid),read(Supply),read(Recovery),read(Iron)};
    }
    void reset(bool notify,int first=0,int last=Count){
        if(!values[0])return;
        for(int i=first;i<last;i++){
            auto* p=values[i];
            if(notify){p->beginChangeGesture();p->setValueNotifyingHost(p->getDefaultValue());p->endChangeGesture();}
            else p->setValue(p->getDefaultValue());
        }
    }
    void write(juce::MemoryOutputStream& out)const{
        out.writeInt(signature);out.writeInt(Count);
        for(auto* p:values)out.writeFloat(p->getValue());
    }
    bool restore(juce::MemoryInputStream* in){
        if(!in||in->getNumBytesRemaining()<8){reset(false);return false;}
        const auto start=in->getPosition();
        const int id=in->readInt(),count=in->readInt();
        if(id!=signature||count<6||count>256||in->getNumBytesRemaining()<4*count){
            in->setPosition(start);reset(false);return false;
        }
        for(int i=0;i<Count;i++){
            const float norm=i<count?in->readFloat():-1;
            auto* p=values[i];
            p->setValueNotifyingHost(norm>=0&&norm<=1?norm:p->getDefaultValue());
        }
        in->setPosition(start+8+4*count);
        return true;
    }
};

// Parameters are appended after all legacy controls. Each optional parallel
// engine can own a separate bank by passing a stable suffix to attach().
class PowerParameters {
public:
    StudioParameters studio;
    enum Index{Tube,Voice,Sag,Bias,Resonance,Response,DynPos,RibPos,DynDist,RibDist,Count};
    static constexpr int stateBytes=8+4*Count;
    static constexpr int signature=0x50575231; // PWR1
    static constexpr const char* labels[Count]={
        "Power tube","Cabinet voice","Sag","Bias","Resonance","Response",
        "Dynamic position","Ribbon position","Dynamic distance","Ribbon distance"};
    std::array<juce::RangedAudioParameter*,Count> values{};
    void attach(juce::AudioProcessor& owner,juce::String suffix={}){
        using namespace juce;
        static constexpr const char* keys[Count]={
            "powerTube","cabVoice","powerSag","powerBias","powerResonance","powerResponse",
            "dynamicPosition","ribbonPosition","dynamicDistance","ribbonDistance"};
        static constexpr float defaults[Count]={0,0,5,5,5,5,28,62,2,2};
        for(int i=0;i<Count;++i){
            ParameterID id(String(keys[i])+suffix,8);
            const auto title=String(labels[i])+(suffix.isEmpty()?String():" "+suffix);
            if(i<=Voice){
                values[i]=new AudioParameterChoice(id,title,
                    StringArray(i==Tube?PowerSettings::tubes:PowerSettings::voices,4),0);
            }else{
                float lo=i>=DynDist?2.f:0.f;
                float hi=i>=DynDist?40.f:i>=DynPos?100.f:10.f;
                auto unit=i>=DynDist?"cm":i>=DynPos?"%":"";
                values[i]=new AudioParameterFloat(id,title,NormalisableRange<float>(lo,hi,.1f),defaults[i],
                                                  AudioParameterFloatAttributes().withLabel(unit));
            }
            owner.addParameter(values[i]);
        }
    }
    float read(int i)const noexcept {return values[i]->convertFrom0to1(values[i]->getValue());}
    PowerSettings snapshot()const noexcept {
        return {int(read(Tube)),int(read(Voice)),read(Sag),read(Bias),read(Resonance),read(Response),
                read(DynPos),read(RibPos),read(DynDist),read(RibDist),studio.snapshot()};
    }
    void loadStage(const PowerSettings& stage,bool notify){
        const float settings[Count]={float(stage.tube),float(stage.voice),stage.sag,stage.bias,stage.resonance,
            stage.response,stage.dynamicPosition,stage.ribbonPosition,stage.dynamicDistance,stage.ribbonDistance};
        for(int i=0;i<Count;++i){
            auto* p=values[i];
            const float norm=p->convertTo0to1(settings[i]);
            if(notify){p->beginChangeGesture();p->setValueNotifyingHost(norm);p->endChangeGesture();}
            else p->setValue(norm);
        }
        studio.reset(notify);
    }
    void reset(bool notify){reset(notify,0,Count);studio.reset(notify);}
    void reset(bool notify,int first,int last=Count){
        for(int i=first;i<last;i++){
            auto* p=values[i];
            if(notify){p->beginChangeGesture();p->setValueNotifyingHost(p->getDefaultValue());p->endChangeGesture();}
            else p->setValue(p->getDefaultValue());
        }
    }
    void write(juce::MemoryOutputStream& out)const{
        out.writeInt(signature);out.writeInt(Count);
        for(auto* p:values)out.writeFloat(p->getValue());
    }
    bool restore(juce::MemoryInputStream* in){
        if(!in||in->getNumBytesRemaining()<stateBytes){reset(false);return false;}
        const auto start=in->getPosition();
        if(in->readInt()!=signature||in->readInt()!=Count){
            in->setPosition(start);reset(false);return false;
        }
        for(auto* p:values){
            auto v=in->readFloat();
            p->setValueNotifyingHost(v>=0.f&&v<=1.f?v:p->getDefaultValue());
        }
        return true;
    }
};
}
