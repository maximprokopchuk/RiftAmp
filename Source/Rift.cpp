#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Drums.h"
#include "PowerParameters.h"
#include "PedalRack.h"
#include "ParallelRig.h"
#include "Calibration.h"
#include "Tuner.h"
#include "Theme.h"
#include "ExternalRig.h"
#include "Library.h"
#include "Scenes.h"

extern "C" const unsigned char riftArtBegin[], riftArtEnd[];
namespace rift {
using namespace juce;
class Processor final: public AudioProcessor {
public:
    static constexpr int legacyCount=power+1;
    Engine engine;
    PowerParameters powerStage;
    PedalRack pedals;
    ParallelRig parallel;
    AudioParameterFloat* pedalExpression=nullptr;
    Library library;
    Scenes scenes;
    CompareLevels compareLevels;
    bool hasScene(int idx)const{return scenes.read(idx).isObject();}
    int activeScene()const{return scenes.current();}
    bool saveScene(int idx,String label){
        if(label.trim().isEmpty())label=patchName();
        if(!scenes.store(idx,patch(label,false)))return false;
        dirty();return true;
    }
    bool recallScene(int idx){
        auto tone=scenes.read(idx);
        if(!tone.isObject()||!recall(tone,true,false))return false;
        scenes.select(idx);dirty();return true;
    }
    void clearScene(int idx){if(scenes.store(idx,{}))dirty();}

    String patchName(){
        if(library.custom.load())return library.userName;
        return presets[getCurrentProgram()];
    }
    // Called on the message thread by the library and A/B button only.
    var patch(String name,bool includeBank=true){
        var result(new DynamicObject),values(new DynamicObject);
        result.getDynamicObject()->setProperty("name",name.trim().substring(0,48));
        result.getDynamicObject()->setProperty("format","RIFT-1");
        result.getDynamicObject()->setProperty("program",getCurrentProgram());
        result.getDynamicObject()->setProperty("custom",library.custom.load());
        for(auto* p:getParameters())if(auto* par=dynamic_cast<RangedAudioParameter*>(p))
            if(Library::sound(par->getParameterID()))values.getDynamicObject()->setProperty(par->getParameterID(),double(par->getValue()));
        result.getDynamicObject()->setProperty("values",values);
        result.getDynamicObject()->setProperty("order",String::toHexString((int64)route().pack()));
        MemoryOutputStream extra;
        pedals.write(extra);parallel.write(extra);
        result.getDynamicObject()->setProperty("rack",extra.getMemoryBlock().toBase64Encoding());
        if(includeBank)scenes.attach(result);
        return result;
    }
    bool recall(const var& data,bool user=true,bool replaceBank=true){
        if(!Library::valid(data)||!Scenes::valid(data))return false;
        PedalBoard board;
        ParallelState lane;
        if(data.hasProperty("rack")){
            MemoryBlock bytes;
            const auto code=data["rack"].toString();
            if(code.length()>4096||!code.startsWith(String(348+8+ParallelRig::bytes)+".")||
               !bytes.fromBase64Encoding(code))return false;
            MemoryInputStream input(bytes,false);
            if(!PedalRack::readPatch(&input,board)||!ParallelRig::decode(&input,lane)||!input.isExhausted())return false;
        }
        pedals.set(board,true);parallel.configure(lane);
        auto* values=data["values"].getDynamicObject();
        program=int(data["program"]);
        for(auto* p:getParameters())if(auto* par=dynamic_cast<RangedAudioParameter*>(p)){
            auto key=par->getParameterID();
            if(!Library::sound(key)||!values->hasProperty(key))continue;
            par->beginChangeGesture();
            par->setValueNotifyingHost(float(values->getProperty(key)));
            par->endChangeGesture();
        }
        if(replaceBank)scenes.replace(data);
        library.userName=data["name"].toString();
        library.custom=user||bool(data["custom"]);
        if(data["order"].isString())flow=Route::unpack(std::uint64_t(data["order"].toString().getHexValue64())).pack();
        dirty();
        return true;
    }
    void compare(){
        auto current=patch(patchName());
        if(!library.other.isVoid())recall(library.other,false);
        library.other=std::move(current);
        library.sideB=!library.sideB;compareLevels.switchSide(library.sideB);
    }
    ExternalRig rig;
    // Explicit, per-project bookmark. The signed URL, file, name and
    // credentials never enter the bookmark. No network request on load.
    std::atomic<int64> toneBookmark{0};
    AudioParameterFloat* cabBlend=nullptr;
    AudioParameterChoice *liveQuality=nullptr,*bounceQuality=nullptr;
    AudioParameterBool* lowTune=nullptr;
    AudioParameterChoice* ampModel=nullptr;
    std::atomic<std::uint64_t> flow{Route{}.pack()};
    Route route()const noexcept{return Route::unpack(flow.load());}
    void syncLatency(){
        const auto r=route();
        const int samples=r.advanced&&(r.skipped&(1<<Route::Amplifier))?0:rig.latency.load();
        if(getLatencySamples()!=samples)setLatencySamples(samples);
    }
    void dirty(){syncLatency();updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));}
    void changeRoute(Route r){if(r.valid()){flow=r.pack();dirty();}}
    bool configureRig(const RigSetup& setup){
        if(!rig.configure(setup))return false;
        dirty();return true;
    }
    static int switchFor(int id){
        constexpr int ids[]={-1,-1,oct,phaser,fuzz,boost,-1,cabinet,eq,chorus,delay,reverb};
        return isPositiveAndBelow(id,12)?ids[id]:-1;
    }
    bool enabledBlock(int id)const{
        if(!isPositiveAndBelow(id,12))return false;
        const int i=switchFor(id);
        if(i>=0)return read(i)>.5f;
        const auto r=route();
        return !r.advanced||!(r.skipped&(1<<id));
    }
    void toggleBlock(int id){
        if(!isPositiveAndBelow(id,12))return;
        const int i=switchFor(id);
        if(i>=0){
            pars[i]->beginChangeGesture();write(i,!enabledBlock(id),true);pars[i]->endChangeGesture();
        }else{
            auto r=route();r.skipped^=1<<id;changeRoute(r);
        }
    }
    Drums drums;
    InputCalibration calibration;
    AudioParameterFloat* inputTrim;
    void applyTrim(float db){
        inputTrim->beginChangeGesture();
        inputTrim->setValueNotifyingHost(inputTrim->convertTo0to1(db));
        inputTrim->endChangeGesture();
    }
    Tuner tuner;
    AudioParameterChoice* beat;
    AudioParameterInt *bpm,*kitVolume;
    AudioParameterBool* drumPlay;
    std::atomic<int> drumStep{-1};
    static constexpr int styleCount=3;
    std::atomic<int> displayStyle{0},skin{0};
    void chooseStyle(int index){
        if(!isPositiveAndBelow(index,styleCount))return;
        if(displayStyle.exchange(index)!=index)
            updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
    }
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
            ParameterID id(s.key,i<legacyCount?1:(i==impact?6:4));
            if(i==channel || i==cabType)
                pars[i]=new AudioParameterChoice(id,s.name,i==channel?StringArray(channels,3):StringArray(cabs,3),int(init[i]));
            else if(s.lo==0&&s.hi==1)
                pars[i]=new AudioParameterBool(id,s.name,s.def>.5f);
            else
                pars[i]=new AudioParameterFloat(id,s.name,NormalisableRange<float>(s.lo,s.hi,s.step),init[i],
                       AudioParameterFloatAttributes().withLabel(s.unit));
            if(i<legacyCount)addParameter(pars[i]);
        }
        StringArray patterns;
        for(auto& g:grooves)patterns.add(g.name);
        addParameter(beat=new AudioParameterChoice(ParameterID("drumPattern",2),"Drum pattern",patterns,0));
        addParameter(bpm=new AudioParameterInt(ParameterID("drumTempo",2),"Drum tempo",40,300,120));
        addParameter(kitVolume=new AudioParameterInt(ParameterID("drumVolume",2),"Drum volume",0,100,38));
        addParameter(drumPlay=new AudioParameterBool(ParameterID("drumPlay",2),"Drum play",false));
        // Append parameters so older AU automation and program indices stay intact.
        addParameter(inputTrim=new AudioParameterFloat(ParameterID("inputCalibration",3),"Input calibration",
            NormalisableRange<float>(InputCalibration::minTenths*.1f,InputCalibration::maxTenths*.1f,.1f),0.f,AudioParameterFloatAttributes().withLabel("dB")));
        for(int i=legacyCount;i<impact;i++)addParameter(pars[i]);
        addParameter(cabBlend=new AudioParameterFloat(ParameterID("cabBlend",5),"Cab B blend",
            NormalisableRange<float>(0,100,.1f),50,AudioParameterFloatAttributes().withLabel("%")));
        const StringArray choices{"Eco 1x","Classic 2x","High 4x"};
        addParameter(liveQuality=new AudioParameterChoice(ParameterID("liveQuality",5),"Live quality",choices,1));
        addParameter(bounceQuality=new AudioParameterChoice(ParameterID("offlineQuality",5),"Offline quality",choices,1));
        addParameter(lowTune=new AudioParameterBool(ParameterID("lowTune",5),"Low Tune",false));
        addParameter(pars[impact]);
        addParameter(ampModel=new AudioParameterChoice(ParameterID("ampModel",7),"Amp model",
            StringArray(headNames,headCount),0));
        powerStage.attach(*this);
        addParameter(pedalExpression=new AudioParameterFloat(ParameterID("pedalExpression",8),"Pedal expression",
            NormalisableRange<float>(0,100,.1f),100.f));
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
        library.custom=false;program=p;scenes.select(-1);
        powerStage.reset(send);
        auto settings=preset(p);
        const float modelIndex=ampModel->convertTo0to1(float(presetHead(p)));
        if(send){
            ampModel->beginChangeGesture();
            ampModel->setValueNotifyingHost(modelIndex);
            ampModel->endChangeGesture();
        }else static_cast<RangedAudioParameter*>(ampModel)->setValue(modelIndex);
        for(int i=0;i<rift::count;i++){
            if(i==power)continue;
            if(send)pars[i]->beginChangeGesture();
            write(i,settings[i],send);
            if(send)pars[i]->endChangeGesture();
        }
    }
    void setCurrentProgram(int p)override{applyPreset(p,false);}
    void prepareToPlay(double sr,int)override{engine.prepare(sr);compareLevels.prepare(sr);parallel.prepare(sr);pedals.prepare(sr);rig.prepare(sr);syncLatency();drums.prepare(sr);calibration.prepare(sr);tuner.prepare(sr);drumStep=-1;peaks[0]=peaks[1]=0.f;}
    void releaseResources()override{calibration.cancel();}
    bool isBusesLayoutSupported(const BusesLayout& layout) const override{
        auto in=layout.getMainInputChannelSet(),out=layout.getMainOutputChannelSet();
        return (in==AudioChannelSet::mono() && (out==in || out==AudioChannelSet::stereo())) ||
               (in==AudioChannelSet::stereo()&&out==in);
    }
    void processBlock(AudioBuffer<float>& audio,MidiBuffer&) override{
        processGuitar(audio);
        mixDrums(audio);
    }
    void processGuitar(AudioBuffer<float>& audio){
        ScopedNoDenormals noDenormals;
        if(!audio.getNumChannels() || !audio.getNumSamples())return;
        const bool mono=getTotalNumInputChannels()==1||audio.getNumChannels()==1;
        calibration.process(audio.getReadPointer(0),mono?nullptr:audio.getReadPointer(1),audio.getNumSamples());
        tuner.push(audio.getReadPointer(0),mono?nullptr:audio.getReadPointer(1),audio.getNumSamples());
        Values v;
        for(int i=0;i<rift::count;++i)v[i]=read(i);
        engine.setHead(ampModel->getIndex());
        const int quality=1<<(isNonRealtime()?bounceQuality:liveQuality)->getIndex();
        const bool low=lowTune->get();
        auto* left=audio.getWritePointer(0);
        auto* right=audio.getNumChannels()>1?audio.getWritePointer(1):nullptr;
        const int n=audio.getNumSamples();
        pedals.setExpression(pedalExpression->get()*.01f);
        pedals.pre(left,mono?nullptr:right,n,v[power]>.5f);
        engine.setPower(powerStage.snapshot());
        engine.setQuality(quality);
        engine.setLowTune(low);
        const auto routing=route();
        engine.setRoute(routing,rig.acquire(),cabBlend->get()*.01f);
        parallel.process(engine,left,right,n,v,mono,calibration.gainDb(inputTrim->get()),quality,low,
                         getLatencySamples(),routing.advanced);
        rig.release();
        pedals.post(left,right,n);
        compareLevels.process(left,right,n,v[power]>.5f);
    }
    void mixDrums(AudioBuffer<float>& audio){
        ScopedNoDenormals noDenormals;
        if(!audio.getNumChannels()||!audio.getNumSamples())return;
        drums.mixInto(audio.getWritePointer(0),audio.getNumChannels()>1?audio.getWritePointer(1):nullptr,
                      audio.getNumSamples(),drumPlay->get()&&read(power)>.5f,beat->getIndex(),bpm->get(),kitVolume->get());
        drumStep.store(drums.position(),std::memory_order_relaxed);
        for(int ch=0;ch<2;ch++){
            float peak=audio.getMagnitude(jmin(ch,audio.getNumChannels()-1),0,audio.getNumSamples());
            float last=peaks[ch].load(std::memory_order_relaxed);
            while(last<peak&&!peaks[ch].compare_exchange_weak(last,peak,std::memory_order_relaxed)){}
        }
    }
    void getStateInformation(MemoryBlock& out)override{
        MemoryOutputStream stream(out,false);stream.writeInt(0x52465431);stream.writeInt(program.load());
        for(int i=0;i<legacyCount;i++)stream.writeFloat(pars[i]->getValue());
        stream.writeInt(beat->getIndex());stream.writeInt(bpm->get());stream.writeInt(kitVolume->get());
        stream.writeFloat(inputTrim->get());
        stream.writeInt(rift::count-legacyCount);
        for(int i=legacyCount;i<rift::count;i++)stream.writeFloat(pars[i]->getValue());
        stream.writeInt(skin.load());stream.writeInt(displayStyle.load());
        stream.writeInt(0x52494731);
        stream.writeInt64(static_cast<int64>(flow.load()));
        stream.writeFloat(cabBlend->get());
        stream.writeInt(liveQuality->getIndex());stream.writeInt(bounceQuality->getIndex());
        stream.writeBool(lowTune->get());
        rig.write(stream);
        // Keep all 0.14 offsets intact, including the variable-size rig.
        stream.writeInt(0x48454144);
        stream.writeInt(ampModel->getIndex());
        stream.writeInt(0x54334b31);stream.writeInt64(toneBookmark.load());
        stream.writeInt(0x584e5431);
        stream.writeFloat(pedalExpression->get());
        powerStage.write(stream);pedals.write(stream);parallel.write(stream);drums.write(stream);
        scenes.write(stream);
    }
    void setStateInformation(const void* data,int n)override{
        if(!data || n<8+4*legacyCount)return;
        MemoryInputStream stream(data,size_t(n),false);
        if(stream.readInt()!=0x52465431)return;
        int idx=stream.readInt();
        if(!isPositiveAndBelow(idx,numPresets))return;
        Values v;
        for(int i=0;i<legacyCount;i++){
            v[i]=stream.readFloat();if(!std::isfinite(v[i])||v[i]<0||v[i]>1)return;
        }
        // Original 0.9 sessions end after the amp parameters. Never autoplay on restore.
        *drumPlay=false;
        const bool hasDrums=stream.getNumBytesRemaining()>=12;
        if(hasDrums){
            *beat=jlimit(0,numGrooves-1,stream.readInt());
            *bpm=jlimit(40,300,stream.readInt());*kitVolume=jlimit(0,100,stream.readInt());
        }else{*beat=0;*bpm=120;*kitVolume=38;}
        // 0.9 and 0.10/0.11 states have no trim. Never restore an audition.
        calibration.cancel();
        const float db=hasDrums&&stream.getNumBytesRemaining()>=4?stream.readFloat():0.f;
        *inputTrim=std::isfinite(db)&&db>=-12.f&&db<=9.f?db:0.f;
        const int extras=hasDrums&&stream.getNumBytesRemaining()>=4?stream.readInt():0;
        for(int i=legacyCount;i<rift::count;i++){
            const float norm=i-legacyCount<extras && stream.getNumBytesRemaining()>=4?stream.readFloat():-1.f;
            v[i]=(norm>=0&&norm<=1)?norm:pars[i]->convertTo0to1(spec[i].def);
        }
        const bool hasSkin=(extras==3||extras==rift::count-legacyCount)&&stream.getNumBytesRemaining()>=4;
        const int savedSkin=hasSkin?stream.readInt():0;
        skin=isPositiveAndBelow(savedSkin,Theme::count)?savedSkin:0;
        const int style=hasSkin&&stream.getNumBytesRemaining()>=4?stream.readInt():0;
        displayStyle=isPositiveAndBelow(style,styleCount)?style:0;
        const bool extraRig=hasSkin&&stream.getNumBytesRemaining()>=25&&stream.readInt()==0x52494731;
        flow=extraRig?Route::unpack(static_cast<std::uint64_t>(stream.readInt64())).pack():Route{}.pack();
        const float blend=extraRig?stream.readFloat():50.f;
        *cabBlend=std::isfinite(blend)?jlimit(0.f,100.f,blend):50.f;
        for(auto* quality:{liveQuality,bounceQuality}){
            const int index=extraRig?stream.readInt():1;
            *quality=isPositiveAndBelow(index,3)?index:1;
        }
        *lowTune=extraRig&&stream.readBool();
        rig.restore(extraRig?&stream:nullptr);syncLatency();
        const bool hasHead=extraRig&&stream.getNumBytesRemaining()>=8&&stream.readInt()==0x48454144;
        const int index=hasHead?stream.readInt():0;
        *ampModel=isPositiveAndBelow(index,headCount)?index:0;
        library.custom=false;program=idx;
        toneBookmark=0;
        if(hasHead&&stream.getNumBytesRemaining()>=12&&stream.readInt()==0x54334b31){
            const auto pin=stream.readInt64();
            if(pin>0&&(pin>>2)>0&&(pin>>2)<=0x7fffffff&&((pin&3)==1||(pin&3)==2))toneBookmark=pin;
        }
        auto* ext=hasHead&&stream.getNumBytesRemaining()>=8&&stream.readInt()==0x584e5431?&stream:nullptr;
        const auto expression=ext?stream.readFloat():100.f;
        *pedalExpression=expression>=0.f&&expression<=100.f?expression:100.f;
        powerStage.restore(ext);pedals.restore(ext);parallel.restore(ext);drums.restore(ext);
        scenes.restore(ext);
        for(int i=0;i<rift::count;i++)pars[i]->setValueNotifyingHost(v[i]);
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
}
#include "Panel.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new rift::Processor();}
