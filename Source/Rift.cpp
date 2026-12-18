#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

extern "C" const unsigned char riftArtBegin[], riftArtEnd[];
namespace rift {
using namespace juce;
class Processor final: public AudioProcessor {
public:
    Engine engine;
    std::array<RangedAudioParameter*,rift::count> pars{};
    std::atomic<int> program{0};
    std::atomic<float> peaks[2]{};
    Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                              .withOutput("Output",AudioChannelSet::stereo(),true)){
        const auto init=preset(0);
        for(int i=0;i<rift::count;i++){
            const auto& s=spec[i];
            ParameterID id(s.key,1);
            if(i==channel || i==cabType)
                pars[i]=new AudioParameterChoice(id,s.name,i==channel?StringArray(channels,3):StringArray(cabs,3),int(init[i]));
            else if(s.lo==0&&s.hi==1)
                pars[i]=new AudioParameterBool(id,s.name,s.def>.5f);
            else
                pars[i]=new AudioParameterFloat(id,s.name,NormalisableRange<float>(s.lo,s.hi,s.step),init[i],
                       AudioParameterFloatAttributes().withLabel(s.unit));
            addParameter(pars[i]);
        }
    }
    const String getName()const override{return "RIFT";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 15;}
    int getNumPrograms()override{return numPresets;}
    int getCurrentProgram()override{return program.load();}
    const String getProgramName(int i)override{return isPositiveAndBelow(i,numPresets)?presets[i]:"";}
    void changeProgramName(int,const String&)override{}
    float read(int i)const{return pars[i]->convertFrom0to1(pars[i]->getValue());}
    void write(int i,float value,bool send){
        float normalized=pars[i]->convertTo0to1(value);
        if(send)pars[i]->setValueNotifyingHost(normalized);
        else pars[i]->setValue(normalized);
    }
    void applyPreset(int p,bool send){
        if(!isPositiveAndBelow(p,numPresets))return;
        program=p;
        auto settings=preset(p);
        for(int i=0;i<rift::count;i++){
            if(i==power)continue;
            if(send)pars[i]->beginChangeGesture();
            write(i,settings[i],send);
            if(send)pars[i]->endChangeGesture();
        }
    }
    void setCurrentProgram(int p)override{applyPreset(p,false);}
    void prepareToPlay(double sr,int)override{engine.prepare(sr);peaks[0]=peaks[1]=0.f;}
    void releaseResources()override{}
    bool isBusesLayoutSupported(const BusesLayout& layout) const override{
        auto in=layout.getMainInputChannelSet(),out=layout.getMainOutputChannelSet();
        return (in==AudioChannelSet::mono() && (out==in || out==AudioChannelSet::stereo())) ||
               (in==AudioChannelSet::stereo()&&out==in);
    }
    void processBlock(AudioBuffer<float>& audio,MidiBuffer&) override{
        ScopedNoDenormals noDenormals;
        if(!audio.getNumChannels() || !audio.getNumSamples())return;
        Values v;
        for(int i=0;i<rift::count;++i)v[i]=read(i);
        engine.process(audio.getWritePointer(0),audio.getNumChannels()>1?audio.getWritePointer(1):nullptr,
                       audio.getNumSamples(),v,getTotalNumInputChannels()==1);
        for(int ch=0;ch<2;ch++){
            float peak=audio.getMagnitude(jmin(ch,audio.getNumChannels()-1),0,audio.getNumSamples());
            float last=peaks[ch].load(std::memory_order_relaxed);
            while(last<peak&&!peaks[ch].compare_exchange_weak(last,peak,std::memory_order_relaxed)){}
        }
    }
    void getStateInformation(MemoryBlock& out)override{
        MemoryOutputStream stream(out,false);stream.writeInt(0x52465431);stream.writeInt(program.load());
        for(auto* par:pars)stream.writeFloat(par->getValue());
    }
    void setStateInformation(const void* data,int n)override{
        if(!data || n<8+4*rift::count)return;
        MemoryInputStream stream(data,size_t(n),false);
        if(stream.readInt()!=0x52465431)return;
        int idx=stream.readInt();
        if(!isPositiveAndBelow(idx,numPresets))return;
        Values v;
        for(auto& val:v){val=stream.readFloat();if(!std::isfinite(val)||val<0||val>1)return;}
        program=idx;
        for(int i=0;i<rift::count;i++)pars[i]->setValueNotifyingHost(v[i]);
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
}
#include "Panel.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new rift::Processor();}
