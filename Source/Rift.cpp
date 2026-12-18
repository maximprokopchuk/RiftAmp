#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Drums.h"
#include "Theme.h"

extern "C" const unsigned char riftArtBegin[], riftArtEnd[];
namespace rift {
using namespace juce;
class Processor final: public AudioProcessor {
public:
    Engine engine;
    Drums drums;
    AudioParameterChoice* beat;
    AudioParameterInt *bpm,*kitVolume;
    AudioParameterBool* drumPlay;
    std::atomic<int> drumStep{-1};
    std::atomic<int> skin{0};
    const Theme& palette() const {return Theme::get(skin.load());}
    void chooseSkin(int index){
        if(!isPositiveAndBelow(index,Theme::count))return;
        if(skin.exchange(index)!=index)
            updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
    }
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
        StringArray patterns;
        for(auto& g:grooves)patterns.add(g.name);
        addParameter(beat=new AudioParameterChoice(ParameterID("drumPattern",2),"Drum pattern",patterns,0));
        addParameter(bpm=new AudioParameterInt(ParameterID("drumTempo",2),"Drum tempo",40,300,120));
        addParameter(kitVolume=new AudioParameterInt(ParameterID("drumVolume",2),"Drum volume",0,100,38));
        addParameter(drumPlay=new AudioParameterBool(ParameterID("drumPlay",2),"Drum play",false));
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
    void prepareToPlay(double sr,int)override{engine.prepare(sr);drums.prepare(sr);drumStep=-1;peaks[0]=peaks[1]=0.f;}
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
        drums.mixInto(audio.getWritePointer(0),audio.getNumChannels()>1?audio.getWritePointer(1):nullptr,
                      audio.getNumSamples(),drumPlay->get()&&v[power]>.5f,beat->getIndex(),bpm->get(),kitVolume->get());
        drumStep.store(drums.position(),std::memory_order_relaxed);
        for(int ch=0;ch<2;ch++){
            float peak=audio.getMagnitude(jmin(ch,audio.getNumChannels()-1),0,audio.getNumSamples());
            float last=peaks[ch].load(std::memory_order_relaxed);
            while(last<peak&&!peaks[ch].compare_exchange_weak(last,peak,std::memory_order_relaxed)){}
        }
    }
    void getStateInformation(MemoryBlock& out)override{
        MemoryOutputStream stream(out,false);stream.writeInt(0x52465431);stream.writeInt(program.load());
        for(auto* par:pars)stream.writeFloat(par->getValue());
        stream.writeInt(beat->getIndex());stream.writeInt(bpm->get());stream.writeInt(kitVolume->get());
        stream.writeInt(skin.load());
    }
    void setStateInformation(const void* data,int n)override{
        if(!data || n<8+4*rift::count)return;
        MemoryInputStream stream(data,size_t(n),false);
        if(stream.readInt()!=0x52465431)return;
        int idx=stream.readInt();
        if(!isPositiveAndBelow(idx,numPresets))return;
        Values v;
        for(auto& val:v){val=stream.readFloat();if(!std::isfinite(val)||val<0||val>1)return;}
        // Original 0.9 sessions end after the amp parameters. Never autoplay on restore.
        *drumPlay=false;
        const bool hasDrums=stream.getNumBytesRemaining()>=12;
        if(hasDrums){
            *beat=jlimit(0,numGrooves-1,stream.readInt());
            *bpm=jlimit(40,300,stream.readInt());*kitVolume=jlimit(0,100,stream.readInt());
        }else{*beat=0;*bpm=120;*kitVolume=38;}
        const int savedSkin=hasDrums&&stream.getNumBytesRemaining()>=4?stream.readInt():0;
        skin=isPositiveAndBelow(savedSkin,Theme::count)?savedSkin:0;
        program=idx;
        for(int i=0;i<rift::count;i++)pars[i]->setValueNotifyingHost(v[i]);
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
}
#include "Panel.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new rift::Processor();}
