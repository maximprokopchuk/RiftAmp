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
#include "MasterEq.h"
#include "Diagnostics.h"
#include "SwitchFade.h"

extern "C" const unsigned char riftArtBegin[], riftArtEnd[];
namespace rift {
using namespace juce;
// New selections use five contiguous host choices. A pre-bank session can
// still play its stored circuit until the musician selects another amp.
class AmpChoice final: public AudioParameterChoice {
    std::atomic<int> restored{-1};
    void valueChanged(int) override {restored=-1;}
    static StringArray labels(){
        StringArray names;
        for(int i:catalogue)names.add(headNames[i]);
        return names;
    }
public:
    AmpChoice& operator=(int choice){AudioParameterChoice::operator=(choice);return *this;}
    AmpChoice():AudioParameterChoice(ParameterID("ampModel",7),"Amp model",labels(),catalogueIndex(factory::head(0))){}
    int head()const noexcept{
        const int old=restored.load();
        return old>=0?old:catalogue[getIndex()];
    }
    void select(int id,bool notify){
        const int choice=catalogueIndex(id);
        const float value=convertTo0to1(float(jmax(0,choice)));
        if(notify){beginChangeGesture();setValueNotifyingHost(value);endChangeGesture();}
        else static_cast<RangedAudioParameter*>(this)->setValue(value);
        restored=choice<0?id:-1;
    }
};
class Processor final: public AudioProcessor {
public:
    static constexpr int legacyCount=power+1;
    Engine engine;
    Diagnostics diagnostics;
    SwitchFade transitions;
    PowerParameters powerStage;
    PedalRack pedals;
    ParallelRig parallel;
    AudioParameterFloat* pedalExpression=nullptr;
    Library library;
    MasterEq masterEq;
    Scenes scenes;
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
        return factory::name(program.load());
    }
    // Portable snapshots are created on the message thread.
    var patch(String name,bool includeBank=true){
        var result(new DynamicObject),values(new DynamicObject);
        result.getDynamicObject()->setProperty("name",name.trim().substring(0,48));
        result.getDynamicObject()->setProperty("format","RIFT-1");
        result.getDynamicObject()->setProperty("program",program.load());
        result.getDynamicObject()->setProperty("ampChoices",headCount);
        result.getDynamicObject()->setProperty("custom",library.custom.load());
        for(auto* p:getParameters())if(auto* par=dynamic_cast<RangedAudioParameter*>(p))
            if(Library::sound(par->getParameterID()))values.getDynamicObject()->setProperty(par->getParameterID(),double(par->getValue()));
        values.getDynamicObject()->setProperty("ampModel",double(currentHead())/(headCount-1));
        if(legacyTone()){
            values.getDynamicObject()->setProperty("modernLead",modernLead.load()?1:0);
            values.getDynamicObject()->setProperty("razorStrike",razorStrike.load()?1:0);
        }
        result.getDynamicObject()->setProperty("values",values);
        result.getDynamicObject()->setProperty("order",String::toHexString((int64)route().pack()));
        MemoryOutputStream extra;
        pedals.write(extra);parallel.write(extra);
        result.getDynamicObject()->setProperty("rack",extra.getMemoryBlock().toBase64Encoding());
        MemoryOutputStream eq;masterEq.write(eq);
        result.getDynamicObject()->setProperty("masterEq",eq.getMemoryBlock().toBase64Encoding());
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
        MasterEqState eq;
        if(data.hasProperty("masterEq")){
            MemoryBlock bytes;
            const auto code=data["masterEq"].toString();
            if(code.length()>4096||(!code.startsWith(String(MasterEq::bytes)+".")&&
               !code.startsWith(String(MasterEq::legacyBytes)+"."))||
               !bytes.fromBase64Encoding(code))return false;
            MemoryInputStream input(bytes,false);
            if(!MasterEq::readPatch(&input,eq)||!input.isExhausted())return false;
        }
        SwitchFade::Edit edit(transitions);
        masterEq.set(eq);
        pedals.set(board,true);parallel.configure(lane);
        auto* values=data["values"].getDynamicObject();
        modernLead=float(data["values"]["modernLead"])>.5f;
        razorStrike=float(data["values"]["razorStrike"])>.5f;
        ampModel->select(Library::modelIndex(data),true);
        if(!values->hasProperty("micTypeA"))powerStage.studio.reset(true);
        program=int(data["program"]);
        for(auto* p:getParameters())if(auto* par=dynamic_cast<RangedAudioParameter*>(p)){
            auto key=par->getParameterID();
            if(key=="ampModel"||!Library::sound(key)||!values->hasProperty(key))continue;
            par->beginChangeGesture();
            par->setValueNotifyingHost(float(values->getProperty(key)));
            par->endChangeGesture();
        }
        if(replaceBank)scenes.replace(data);
        library.userName=data["name"].toString();
        library.custom=user||bool(data["custom"]);
        ++library.generation;
        if(data["order"].isString())flow=Route::unpack(std::uint64_t(data["order"].toString().getHexValue64())).pack();
        dirty();
        return true;
    }
    ExternalRig rig;
    // Explicit, per-project bookmark. The signed URL, file, name and
    // credentials never enter the bookmark. No network request on load.
    std::atomic<int64> toneBookmark{0};
    AudioParameterFloat* cabBlend=nullptr;
    AudioParameterChoice *liveQuality=nullptr,*bounceQuality=nullptr;
    AudioParameterBool* lowTune=nullptr;
    AmpChoice* ampModel=nullptr;
    // Read-only compatibility data, never selectable as modes.
    std::atomic<bool> modernLead{false},razorStrike{false};
    int currentHead()const noexcept{return ampModel->head();}
    bool legacyTone()const noexcept{return program.load()<factory::first;}
    void selectHead(int head){
        SwitchFade::Edit edit(transitions);
        if(legacyTone()&&catalogueIndex(head)>=0)program=factory::first;
        ampModel->select(head,true);
    }
    static constexpr int strikeTag=0x53545231; // STR1, optional after MOD1
    static constexpr int modernTag=0x4d4f4431; // MOD1, appended after 0.18 scenes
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
private:
    // These are audio-thread snapshots, never serialized. Retain the same JUCE
    // normalisation round trip as previous versions on all cache misses.
    struct Controls {
        Values values{};
        PowerSettings power;
        unsigned epoch=0;
        int head=0,quality=2;
        bool low=false,offline=false,focused=false,modern=false,strike=false;
        float expression=1,blend=0;
        std::uint64_t routing=0;
    } playing;
    std::array<AudioParameterFloat*,rift::count> continuous{};
    Values previous{},mapped{};
    bool cold=true;
    void readControls()noexcept{
        const unsigned epoch=transitions.epoch();
        if(!cold&&transitions.editing())return;
        Controls next;
        for(int i=0;i<rift::count;++i){
            if(auto* f=continuous[i]){
                const float raw=f->get();
                if(cold||raw!=previous[i]){
                    mapped[i]=f->convertFrom0to1(f->convertTo0to1(raw));
                    previous[i]=raw;
                }
                next.values[i]=mapped[i];
            }else next.values[i]=read(i);
        }
        next.epoch=epoch;next.head=currentHead();
        next.focused=!legacyTone();
        next.modern=!next.focused&&modernLead.load();
        next.strike=!next.focused&&razorStrike.load();
        next.offline=isNonRealtime();
        next.quality=1<<(next.offline?bounceQuality:liveQuality)->getIndex();
        next.low=lowTune->get();next.power=powerStage.snapshot();
        next.expression=pedalExpression->get()*.01f;next.blend=cabBlend->get()*.01f;
        next.routing=flow.load();
        if(!cold&&(transitions.editing()||epoch!=transitions.epoch()))return;
        playing=next;cold=false;
    }
public:
    std::atomic<int> program{factory::first};
    std::atomic<float> peaks[2]{};
    Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                              .withOutput("Output",AudioChannelSet::stereo(),true)){
        const auto init=factory::tone(0);
        for(int i=0;i<rift::count;i++){
            const auto& s=spec[i];
            ParameterID id(s.key,i<legacyCount?1:(i==impact?6:4));
            if(i==channel || i==cabType)
                pars[i]=new AudioParameterChoice(id,s.name,i==channel?StringArray(channels,3):StringArray(cabs,3),int(init[i]));
            else if(s.lo==0&&s.hi==1)
                pars[i]=new AudioParameterBool(id,s.name,init[i]>.5f);
            else
                pars[i]=continuous[i]=new AudioParameterFloat(id,s.name,NormalisableRange<float>(s.lo,s.hi,s.step),init[i],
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
        addParameter(ampModel=new AmpChoice());
        powerStage.attach(*this);
        addParameter(pedalExpression=new AudioParameterFloat(ParameterID("pedalExpression",8),"Pedal expression",
            NormalisableRange<float>(0,100,.1f),100.f));
        powerStage.studio.attach(*this);
    }
    const String getName()const override{return "RIFT";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 15;}
    int getNumPrograms()override{return factory::size;}
    int getCurrentProgram()override{return jmax(0,program.load()-factory::first);}
    const String getProgramName(int i)override{return isPositiveAndBelow(i,factory::size)?factory::bank[i].name:"";}
    void changeProgramName(int,const String&)override{}
    float read(int i)const{return i==channel&&singleChannel(currentHead())?2.f:pars[i]->convertFrom0to1(pars[i]->getValue());}
    void write(int i,float value,bool send){
        float normalized=pars[i]->convertTo0to1(value);
        if(send)pars[i]->setValueNotifyingHost(normalized);
        else pars[i]->setValue(normalized);
    }
    void applyPreset(int p,bool send){
        if(isPositiveAndBelow(p,factory::size))applyStoredProgram(factory::first+p,send);
    }
    void applyStoredProgram(int id,bool send){
        if(!isPositiveAndBelow(id,factory::end))return;
        SwitchFade::Edit edit(transitions);
        library.custom=false;program=id;scenes.select(-1);++library.generation;
        powerStage.reset(send);
        modernLead=id<factory::first;razorStrike=false;
        const auto settings=id<factory::first?preset(id):factory::tone(id-factory::first);
        ampModel->select(factory::storedHead(id),send);
        for(int i=0;i<rift::count;i++){
            if(i==power)continue;
            if(send)pars[i]->beginChangeGesture();
            write(i,settings[i],send);
            if(send)pars[i]->endChangeGesture();
        }
    }
    void setCurrentProgram(int p)override{applyPreset(p,false);}
    void prepareToPlay(double sr,int)override{
        engine.prepare(sr);masterEq.prepare(sr);parallel.prepare(sr);pedals.prepare(sr);rig.prepare(sr);syncLatency();
        drums.prepare(sr);calibration.prepare(sr);tuner.prepare(sr);drumStep=-1;peaks[0]=peaks[1]=0.f;
        cold=true;transitions.prepare(sr);diagnostics.prepare(sr);
    }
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
        diagnostics.begin();
        const bool mono=getTotalNumInputChannels()==1||audio.getNumChannels()==1;
        calibration.process(audio.getReadPointer(0),mono?nullptr:audio.getReadPointer(1),audio.getNumSamples());
        tuner.push(audio.getReadPointer(0),mono?nullptr:audio.getReadPointer(1),audio.getNumSamples());
        readControls();
        const auto& v=playing.values;
        engine.setFocused(playing.focused);
        engine.setModern(playing.modern);
        engine.setStrike(playing.strike);
        engine.setHead(playing.head);
        const int quality=playing.quality;
        const bool low=playing.low;
        auto* left=audio.getWritePointer(0);
        auto* right=audio.getNumChannels()>1?audio.getWritePointer(1):nullptr;
        const int n=audio.getNumSamples();
        pedals.setExpression(playing.expression);
        pedals.pre(left,mono?nullptr:right,n,v[power]>.5f);
        engine.setPower(playing.power);
        engine.setQuality(quality);
        engine.setLowTune(low);
        const auto routing=Route::unpack(playing.routing);
        engine.setRoute(routing,rig.acquire(),playing.blend);
        parallel.process(engine,left,right,n,v,mono,calibration.gainDb(inputTrim->get()),quality,low,
                         getLatencySamples(),routing.advanced);
        rig.release();
        pedals.post(left,right,n);
        masterEq.process(left,right,n,v[power]>.5f);
        // Entering the advanced editor alone need not disturb the signal.
        const bool reordered=routing.advanced&&(routing.skipped||routing.order!=Route::standard);
        transitions.finish(left,right,n,playing.epoch,pedals.topology(),v,reordered?playing.routing:0);
    }
    void mixDrums(AudioBuffer<float>& audio){
        ScopedNoDenormals noDenormals;
        if(!audio.getNumChannels()||!audio.getNumSamples())return;
        drums.setHost(getPlayHead());
        drums.mixInto(audio.getWritePointer(0),audio.getNumChannels()>1?audio.getWritePointer(1):nullptr,
                      audio.getNumSamples(),drumPlay->get()&&read(power)>.5f,beat->getIndex(),bpm->get(),kitVolume->get());
        drumStep.store(drums.position(),std::memory_order_relaxed);
        for(int ch=0;ch<2;ch++){
            float peak=audio.getMagnitude(jmin(ch,audio.getNumChannels()-1),0,audio.getNumSamples());
            float last=peaks[ch].load(std::memory_order_relaxed);
            while(last<peak&&!peaks[ch].compare_exchange_weak(last,peak,std::memory_order_relaxed)){}
        }
        diagnostics.finish(audio.getNumSamples(),getLatencySamples(),playing.quality,pedals.activeCount(),playing.offline);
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
        stream.writeInt(currentHead());
        stream.writeInt(0x54334b31);stream.writeInt64(toneBookmark.load());
        stream.writeInt(0x584e5431);
        stream.writeFloat(pedalExpression->get());
        powerStage.write(stream);pedals.write(stream);parallel.write(stream);drums.write(stream);
        drums.writeSong(stream);powerStage.studio.write(stream);masterEq.write(stream);scenes.write(stream);
        stream.writeInt(modernTag);stream.writeBool(modernLead.load());
        if(razorStrike.load())stream.writeInt(strikeTag);
    }
    void setStateInformation(const void* data,int n)override{
        if(!data || n<8+4*legacyCount)return;
        MemoryInputStream stream(data,size_t(n),false);
        if(stream.readInt()!=0x52465431)return;
        int idx=stream.readInt();
        if(!isPositiveAndBelow(idx,factory::end))return;
        Values v;
        for(int i=0;i<legacyCount;i++){
            v[i]=stream.readFloat();if(!std::isfinite(v[i])||v[i]<0||v[i]>1)return;
        }
        SwitchFade::Edit edit(transitions);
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
        ampModel->select(isPositiveAndBelow(index,headCount)?index:0,false);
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
        drums.restoreSong(ext);powerStage.studio.restore(ext);masterEq.restore(ext);scenes.restore(ext);
        const bool voice=ext&&stream.getNumBytesRemaining()>=5&&stream.readInt()==modernTag;
        modernLead=voice&&stream.readByte()==1;
        razorStrike=voice&&stream.getNumBytesRemaining()>=4&&stream.readInt()==strikeTag;
        ++library.generation;
        for(int i=0;i<rift::count;i++)pars[i]->setValueNotifyingHost(v[i]);
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
}
#include "Panel.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new rift::Processor();}
