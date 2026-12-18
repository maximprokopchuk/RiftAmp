#pragma once
#include "Power.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace rift {
// Parameters are appended after all legacy controls. Each optional parallel
// engine can own a separate bank by passing a stable suffix to attach().
class PowerParameters {
public:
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
                read(DynPos),read(RibPos),read(DynDist),read(RibDist)};
    }
    void reset(bool notify,int first=0,int last=Count){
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
