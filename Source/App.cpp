#include <juce_audio_devices/juce_audio_devices.h>
#include "Rift.cpp"
#include "Monitoring.h"
#include "PracticeView.h"
#include "FootControl.h"
#if JUCE_MAC
 #import <AVFoundation/AVFoundation.h>
#endif

namespace rift {
// Keep hardware management in the app. A plug-in always uses the host's buses.
struct LiveIO final : AudioIODeviceCallback {
    Processor proc;
    practice::Session practice;
    juce::AudioBuffer<float> block;
    std::atomic<bool> monitor{false};
    std::atomic<float> inputPeak{0},guitarPeak{0};
    float inputFade=0,monitorGain=0,monitorStep=0;
    bool monitoring=false;
    // Standalone bypass is a temporary listening choice. The DAW still
    // restores its own Power parameter, including automation and bypass.
    void restore(const MemoryBlock& data){
        proc.setStateInformation(data.getData(),int(data.getSize()));
        // A session from a previous standalone version may still wait for a DAW.
        auto song=proc.drums.song();
        if(song.follow){song.follow=false;proc.drums.changeSong(song);}
        proc.write(power,1.f,false);
        monitor=false;
    }
    static void meter(std::atomic<float>& peak,float value) noexcept {
        // One audio writer. The UI can only exchange the maximum for zero.
        if(value>peak.load(std::memory_order_relaxed))peak.store(value,std::memory_order_relaxed);
    }
    void start(double rate,int size){
        monitor=monitoring=false;inputFade=monitorGain=0;inputPeak=guitarPeak=0;
        monitorStep=1.f/float(jmax(1.0,rate*.004));
        proc.setPlayConfigDetails(1,2,rate,size);
        proc.prepareToPlay(rate,size);
        practice.prepare(roundToInt(rate));
        block.setSize(2,jmax(64,size));
    }
    void audioDeviceAboutToStart(AudioIODevice* d) override {
        start(d->getCurrentSampleRate(),d->getCurrentBufferSizeSamples());
        proc.diagnostics.device(d->getInputLatencyInSamples(),d->getOutputLatencyInSamples());
    }
    void audioDeviceStopped() override {monitor=false;practice.suspend();proc.releaseResources();}
    void render(const float* in,float* const* outputs,int channels,int frames){
        ScopedNoDenormals noDenormals;
        if(!channels||block.getNumSamples()<=0)return;
        float peak=0,wetPeak=0;
        const bool listen=in&&monitor.load();
        if(listen&&!monitoring){
            proc.engine.discardTails();proc.parallel.discardTails();proc.pedals.discardTails();proc.matrix.discardTails();
        }
        monitoring=listen;
        const float target=listen?1.f:0.f;
        for(int pos=0;pos<frames;){
            int n=jmin(block.getNumSamples(),frames-pos);
            juce::AudioBuffer<float> audio(block.getArrayOfWritePointers(),2,n);
            for(int i=0;i<n;++i){
                float x=in?in[pos+i]:0.f;
                peak=jmax(peak,std::abs(x));
                inputFade+=std::clamp(target-inputFade,-.005f,.005f);
                audio.setSample(0,i,x*inputFade);
            }
            audio.clear(1,0,n);
            proc.processGuitar(audio);
            // Gate the return as well as the send. Silence pending effects
            // when Monitor is off, without muting drums, loops or backing.
            auto* l=audio.getWritePointer(0);
            auto* r=audio.getWritePointer(1);
            for(int i=0;i<n;++i){
                monitorGain+=std::clamp(target-monitorGain,-monitorStep,monitorStep);
                l[i]*=monitorGain;r[i]*=monitorGain;
                wetPeak=jmax(wetPeak,std::abs(l[i]),std::abs(r[i]));
            }
            practice.loop.setBarOffset(proc.drumPlay->get()&&proc.read(power)>.5f?proc.drums.framesToBar(proc.bpm->get()):-1);
            const bool mixed=practice.process(target>0?in+pos:nullptr,
                                              audio.getWritePointer(0),audio.getWritePointer(1),n);
            proc.mixDrums(audio);
            if(mixed)for(int ch=0;ch<2;++ch)
                FloatVectorOperations::clip(audio.getWritePointer(ch),audio.getReadPointer(ch),-1.f,1.f,n);
            for(int ch=0;ch<channels;++ch){
                if(!outputs[ch])continue;
                auto* out=outputs[ch]+pos;
                if(ch>=2)FloatVectorOperations::clear(out,n);
                else if(channels==1){
                    for(int i=0;i<n;++i)out[i]=.5f*(audio.getSample(0,i)+audio.getSample(1,i));
                }else FloatVectorOperations::copy(out,audio.getReadPointer(ch),n);
            }
            pos+=n;
        }
        meter(inputPeak,peak);meter(guitarPeak,wetPeak);
    }
    void audioDeviceIOCallbackWithContext(const float* const* in,int ni,float* const* out,int no,int n,
                                          const AudioIODeviceCallbackContext&) override {
        render(ni>0?in[0]:nullptr,out,no,n);
    }
};

static const Colour ivory{0xfff9ead4},lava{0xffffa448},dark{0xff141313};
static void styleButton(TextButton& b){
    b.setColour(TextButton::buttonColourId,Colour(0xff302924));
    b.setColour(TextButton::buttonOnColourId,lava);
    b.setColour(TextButton::textColourOffId,ivory);
    b.setColour(TextButton::textColourOnId,Colours::black);
}
// A saved setup takes precedence. JUCE picks the driver default for
// unsupported sizes. Also retry the default if an advertised size fails.
static String openDevices(AudioDeviceManager& manager,bool input,const XmlElement* saved,
                          int requested=monitoring::initialBuffer){
    const int ins=input?1:0;
    if(saved||!input)return manager.initialise(ins,2,saved,true);
    AudioDeviceManager::AudioDeviceSetup preferred;
    preferred.bufferSize=requested;
    auto err=manager.initialise(ins,2,nullptr,true,{},&preferred);
    if(err.isNotEmpty())return manager.initialise(ins,2,nullptr,true);
    return err;
}

class Settings final : public juce::Component {
    AudioDeviceManager& manager;
    LiveIO& live;
    ComboBox driver,inName,outName,inChan,outChan,rate,buffer;
    std::array<ComboBox*,7> menus{&driver,&inName,&inChan,&outName,&outChan,&rate,&buffer};
    const char* names[7]={"Driver","Input device","Guitar input","Output device","Speakers / headphones","Sample rate","Buffer size"};
    TextButton rescan{"Rescan"},test{"Test output"},done{"Done"},quick{"Low latency"};
    String error,latency;
    bool splitDevices=false;
    int quickSize=0,preferredBuffer=monitoring::initialBuffer;
    bool inputPermitted=true;
    void apply(AudioDeviceManager::AudioDeviceSetup s,bool routeChanged=false){
        live.monitor=false;
        auto prev=manager.getAudioDeviceSetup();
        error=manager.setAudioDeviceSetup(s,true);
        if(error.isNotEmpty()&&routeChanged&&s.bufferSize>0){
            s.bufferSize=0;
            error=manager.setAudioDeviceSetup(s,true);
        }
        if(error.isNotEmpty())manager.setAudioDeviceSetup(prev,true);
        refresh();
    }
    void chooseBuffer(int frames){
        auto s=manager.getAudioDeviceSetup();
        if(frames<=0||frames==s.bufferSize)return;
        s.bufferSize=frames;
        apply(s);
        if(error.isEmpty())preferredBuffer=manager.getAudioDeviceSetup().bufferSize;
    }
    void deviceChange(bool inputChanged){
        auto s=manager.getAudioDeviceSetup();
        auto* type=manager.getCurrentDeviceTypeObject();
        if(!type)return;
        const bool shared=!type->hasSeparateInputsAndOutputs();
        if(inputChanged||shared){
            s.inputDeviceName=shared?outName.getText():(inName.getSelectedId()==1?String():inName.getText());
            if(!inputPermitted)s.inputDeviceName.clear();
            s.inputChannels.clear();s.useDefaultInputChannels=false;
            if(s.inputDeviceName.isNotEmpty())s.inputChannels.setBit(0);
        }
        if(!inputChanged||shared){
            s.outputDeviceName=outName.getText();s.outputChannels.clear();s.useDefaultOutputChannels=true;
        }
        // Preserve the choice even through an intermediate device pair
        // that cannot run that size. JUCE negotiates the actual buffer.
        s.sampleRate=0;
        s.bufferSize=preferredBuffer;
        apply(s,true);
    }
    void updateChannels(bool inputChanged){
        auto* d=manager.getCurrentAudioDevice();
        if(!d)return;
        auto s=manager.getAudioDeviceSetup();
        if(inputChanged){
            int i=inChan.getSelectedItemIndex();if(i<0)return;
            s.inputChannels.clear();s.inputChannels.setBit(i);s.useDefaultInputChannels=false;
        }else{
            int i=2*outChan.getSelectedItemIndex();if(i<0)return;
            s.outputChannels.clear();s.outputChannels.setBit(i);
            if(i+1<d->getOutputChannelNames().size())s.outputChannels.setBit(i+1);
            s.useDefaultOutputChannels=false;
        }
        apply(s);
    }
    void select(ComboBox& b,const StringArray& entries,String current){
        b.clear(dontSendNotification);
        for(int i=0;i<entries.size();i++)b.addItem(entries[i],i+1);
        b.setSelectedId(entries.indexOf(current)+1,dontSendNotification);
    }
public:
    TextButton midiSelect{"MIDI"};
    explicit Settings(AudioDeviceManager& m,LiveIO& l):manager(m),live(l){
        for(auto* cb:menus){
            cb->setColour(ComboBox::backgroundColourId,Colour(0xff100f0e));
            cb->setColour(ComboBox::outlineColourId,Colour(0xff514740));
            cb->setColour(ComboBox::textColourId,ivory);cb->setColour(ComboBox::arrowColourId,lava);
            cb->setTextWhenNothingSelected("Unavailable");
            addAndMakeVisible(cb);
        }
        for(int i=0;i<7;++i)menus[i]->setTitle(names[i]);
        for(auto* b:{&rescan,&test,&done,&quick,&midiSelect}){styleButton(*b);addAndMakeVisible(b);}
        quick.setColour(TextButton::buttonColourId,Colour(0xff462d1e));
        quick.setColour(TextButton::textColourOffId,lava);
        quick.onClick=[this]{chooseBuffer(quickSize);};
        done.setColour(TextButton::buttonColourId,lava);done.setColour(TextButton::textColourOffId,Colours::black);
        driver.onChange=[this]{live.monitor=false;manager.setCurrentAudioDeviceType(driver.getText(),true);refresh();};
        inName.onChange=[this]{deviceChange(true);};outName.onChange=[this]{deviceChange(false);};
        inChan.onChange=[this]{updateChannels(true);};outChan.onChange=[this]{updateChannels(false);};
        rate.onChange=[this]{
            auto s=manager.getAudioDeviceSetup();
            s.sampleRate=rate.getSelectedId();s.bufferSize=preferredBuffer;
            apply(s,true);
        };
        buffer.onChange=[this]{chooseBuffer(buffer.getSelectedId());};
        test.onClick=[this]{live.monitor=false;manager.playTestSound();};
        done.onClick=[this]{setVisible(false);};
        rescan.onClick=[this]{
            live.monitor=false;
            for(auto* type:manager.getAvailableDeviceTypes())type->scanForDevices();
            if(!manager.getCurrentAudioDevice())error=openDevices(manager,inputPermitted,nullptr,preferredBuffer);
            refresh();
        };
    }
    void setPermission(bool allowed,const String& message,const XmlElement* saved){
        inputPermitted=allowed;
        if(saved)preferredBuffer=saved->getIntAttribute("audioDeviceBufferSize",monitoring::initialBuffer);
        error=message;refresh();
    }
    void refresh(){
        StringArray drivers;
        for(auto* t:manager.getAvailableDeviceTypes())drivers.add(t->getTypeName());
        auto* type=manager.getCurrentDeviceTypeObject();
        select(driver,drivers,type?type->getTypeName():String());
        auto s=manager.getAudioDeviceSetup();
        if(type){
            StringArray inputs=type->getDeviceNames(true);
            inputs.insert(0,"No input");
            select(inName,inputs,s.inputDeviceName.isEmpty()?inputs[0]:s.inputDeviceName);
            select(outName,type->getDeviceNames(false),s.outputDeviceName);
            inName.setEnabled(inputPermitted&&type->hasSeparateInputsAndOutputs());
        }
        for(auto* c:{&inChan,&outChan,&rate,&buffer})c->clear(dontSendNotification);
        auto* d=manager.getCurrentAudioDevice();
        test.setEnabled(d!=nullptr);
        quickSize=0;splitDevices=false;
        latency="Unavailable";
        if(d){
            auto inputs=d->getInputChannelNames();
            auto outputs=d->getOutputChannelNames();
            for(int i=0;i<inputs.size();++i)inChan.addItem(String(i+1)+"   "+inputs[i],i+1);
            inChan.setSelectedId(d->getActiveInputChannels().findNextSetBit(0)+1,dontSendNotification);
            for(int i=0;i<outputs.size();i+=2)
                outChan.addItem(String(i+1)+(i+1<outputs.size()?" + "+String(i+2):String())+"   "+outputs[i],i/2+1);
            outChan.setSelectedId(1+d->getActiveOutputChannels().findNextSetBit(0)/2,dontSendNotification);
            for(double f:d->getAvailableSampleRates())if(f>=32000&&f<=192000)rate.addItem(String(int(f))+" Hz",int(f));
            auto sizes=d->getAvailableBufferSizes();
            for(int b:sizes)if(b>0)buffer.addItem(String(b)+" samples",b);
            if(!d->getActiveInputChannels().isZero()&&!d->getActiveOutputChannels().isZero()){
                quickSize=monitoring::quickBuffer(sizes,s.sampleRate,s.bufferSize);
                splitDevices=s.inputDeviceName!=s.outputDeviceName;
                double ms=monitoring::deviceMilliseconds(s.sampleRate,d->getInputLatencyInSamples(),
                                                          d->getOutputLatencyInSamples());
                if(ms>0)latency=String(ms,1)+" ms";
            }
            rate.setSelectedId(roundToInt(s.sampleRate),dontSendNotification);
            buffer.setSelectedId(s.bufferSize,dontSendNotification);
        }
        quick.setEnabled(quickSize>0);
        quick.setButtonText(uiText("Low latency","Быстро")+(quickSize>0?"  /  "+String(quickSize)+" smp":String()));
        done.setButtonText(uiText("Done","Готово"));
        rescan.setButtonText(uiText("Rescan","Обновить"));
        test.setButtonText(uiText("Test output","Тест выхода"));
        inChan.setEnabled(inputPermitted&&s.inputDeviceName.isNotEmpty()&&inChan.getNumItems()>0);
        repaint();
    }
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(588,514);}
    void resized()override{
        auto r=card();
        for(int i=0;i<7;++i)menus[i]->setBounds(r.getX()+216,r.getY()+60+i*42,344,32);
        quick.setBounds(r.getRight()-195,r.getY()+357,167,32);
        rescan.setBounds(r.getX()+28,r.getBottom()-58,106,33);
        midiSelect.setBounds(r.getX()+290,r.getBottom()-58,106,33);
        test.setBounds(r.getX()+144,r.getBottom()-58,130,33);
        done.setBounds(r.getRight()-134,r.getBottom()-58,106,33);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xc5090808));auto r=card();
        g.setColour(Colour(0xff201d1b));g.fillRoundedRectangle(r.toFloat(),14);
        g.setColour(Colour(0xff6d5440));g.drawRoundedRectangle(r.toFloat(),14,1);
        g.setColour(lava);g.setFont(FontOptions(19,Font::bold).withKerningFactor(.06f));
        g.drawText(uiText("AUDIO SETTINGS","НАСТРОЙКИ АУДИО"),r.getX()+28,r.getY()+16,300,30,Justification::centredLeft);
        g.setColour(ivory);g.setFont(FontOptions(15));
        static constexpr const char* ru[]={"Драйвер","Устройство входа","Гитарный вход","Устройство выхода","Динамики / наушники","Частота","Размер буфера"};
        for(int i=0;i<7;++i)g.drawText(uiText(names[i],ru[i]),r.getX()+28,menus[i]->getY(),180,32,Justification::centredLeft);
        auto info=Rectangle<int>(r.getX()+28,r.getY()+351,534,44);
        g.setColour(Colour(0xff171411));g.fillRoundedRectangle(info.toFloat(),7);
        g.setColour(Colour(0xffd0bcaa));g.setFont(FontOptions(14));
        g.drawText(uiText("Device I/O estimate","Задержка входа и выхода"),info.getX()+12,info.getY(),164,44,Justification::centredLeft);
        g.setColour(ivory);g.setFont(FontOptions(15,Font::bold));
        g.drawText(latency,info.getX()+188,info.getY(),145,44,Justification::centredLeft);
        String msg=splitDevices?uiText("For less delay, use the same interface for guitar and headphones.","Для меньшей задержки подключи гитару и наушники к одной карте.")
                               :uiText("If audio crackles, raise the buffer size.","Если звук трещит, увеличь буфер.");
        msg+=uiText(" After Done, choose Enable monitor to hear the guitar."," Нажми «Готово», затем «Вкл. мониторинг», чтобы услышать гитару.");
        if(!manager.getCurrentAudioDevice())msg=uiText("No audio device. Connect an interface and choose Rescan.","Нет аудиоустройства. Подключи карту и нажми «Обновить».");
        if(!inputPermitted)msg=uiText("Input access denied. Allow RIFT to use the microphone in System Settings.","Нет доступа ко входу. Разреши RIFT использовать микрофон в настройках системы.");
        if(error.isNotEmpty())msg=error;
        g.setColour(error.isEmpty()?Colour(0xffd0bcaa):lava);
        g.setFont(FontOptions(14));g.drawFittedText(msg,r.getX()+28,r.getY()+400,534,46,Justification::centredLeft,3);
    }
};

class DesktopAmp final : public juce::Component,private Timer,private ChangeListener {
    AudioDeviceManager manager;
    LiveIO live;
    Panel panel{live.proc,&live.monitor};
    Settings settings{manager,live};
    FootControl foot;
    PracticeView tools{live.practice,live.monitor,panel.rhythmBar()};
    TextButton practiceButton,devices,monitor;
    Colour lastAccent;
    void updateStrip(){
        const auto& theme=live.proc.palette();
        if(lastAccent!=theme.accent){
            lastAccent=theme.accent;
            for(auto* b:{&devices,&monitor,&practiceButton}){
                b->setColour(TextButton::buttonColourId,theme.tint(0xff302924));
                b->setColour(TextButton::textColourOffId,theme.text);
                b->setColour(TextButton::buttonOnColourId,b==&monitor?Colour(0xff91dc9f):theme.accent);
                b->setColour(TextButton::textColourOnId,theme.background);
                b->setColour(ComboBox::outlineColourId,theme.tint(0xff695544));
            }
            practiceButton.setColour(TextButton::textColourOffId,theme.accent);
        }
        monitor.setToggleState(live.monitor.load(),dontSendNotification);
        monitor.setButtonText(live.monitor?uiText("MONITOR ON","МОНИТОР ВКЛ"):uiText("Enable monitor","Вкл. мониторинг"));
        devices.setButtonText(getWidth()<840?uiText("Audio","Аудио"):uiText("Audio settings","Настройки аудио"));
        const auto indicator=tools.indicator();
        practiceButton.setButtonText(indicator.isEmpty()?uiText("Record DI  /  Looper  /  Backing","Запись DI  /  Лупер  /  Минус"):indicator);
        const bool active=live.practice.player.playing||live.practice.loop.mode==practice::Mode::playing;
        practiceButton.setToggleState(tools.isVisible()||active||indicator.isNotEmpty(),dontSendNotification);
    }
    File file;
    bool opened=false;
    float level=0,guitarLevel=0;
    void changeListenerCallback(ChangeBroadcaster*)override{
        settings.refresh();repaint(0,0,getWidth(),48);
    }
    void timerCallback()override{
        auto* d=manager.getCurrentAudioDevice();
        const bool available=d&&!d->getActiveInputChannels().isZero()&&!d->getActiveOutputChannels().isZero();
        monitor.setEnabled(available);
        if(!available)live.monitor=false;
        tools.setInputAvailable(available);
        tools.refresh();
        updateStrip();
        level=jmax(.82f*level,live.inputPeak.exchange(0));
        guitarLevel=jmax(.82f*guitarLevel,live.guitarPeak.exchange(0));
        repaint(0,0,getWidth(),46);
    }
public:
    DesktopAmp(){
        addAndMakeVisible(panel);
        for(auto* b:{&devices,&monitor,&practiceButton}){styleButton(*b);addAndMakeVisible(b);}
        monitor.setEnabled(false);
        addChildComponent(tools);
        practiceButton.onClick=[this]{
            tools.setVisible(!tools.isVisible());
            if(tools.isVisible()){tools.applyTheme(live.proc.palette());tools.grabKeyboardFocus();}
            timerCallback();
        };
        addChildComponent(settings);addChildComponent(foot);
        settings.midiSelect.onClick=[this]{foot.open();};
        foot.action=[this](int cc,int value){
            auto& p=live.proc;
            if(cc==-1){if(isPositiveAndBelow(value,factory::size))p.applyPreset(value,true);return;}
            if(cc==11){p.pedalExpression->setValueNotifyingHost(value/127.f);return;}
            if(cc>=20&&cc<=23){
                constexpr int ids[]={Route::Drive,Route::Delay,Route::Reverb,Route::Chorus};
                p.toggleBlock(ids[cc-20]);return;
            }
            if(cc==24)*p.drumPlay=!p.drumPlay->get();
            if(cc==26||cc==27)p.applyPreset((p.getCurrentProgram()+factory::size+(cc==26?-1:1))%factory::size,true);
            if(cc>=31&&cc<=34)p.recallScene(cc-31);
            if(cc==35||cc==36)panel.songFromController(cc==35?-1:1);
            if(cc==37||cc==38){
                auto* param=p.pars[cc==37?gain:output];
                param->setValueNotifyingHost(value/127.f);
            }
            if(cc==39)*p.kitVolume=roundToInt(value*100.f/127);
            if(cc>=28&&cc<=30)live.practice.loop.request(cc==28?practice::Action::pedal:cc==29?practice::Action::stop:practice::Action::play);
        };
        devices.onClick=[this]{settings.refresh();settings.setVisible(true);};
        monitor.onClick=[this]{live.monitor=!live.monitor.load();timerCallback();};
        setSize(990,814);setOpaque(true);
    }
    void open(bool allowed){
        if(opened)return;
        opened=true;
        file=File::getSpecialLocation(File::userApplicationDataDirectory)
#if JUCE_MAC
            .getChildFile("Application Support")
#endif
            .getChildFile("Rift Audio").getChildFile("RIFT").getChildFile("settings.xml");
        std::unique_ptr<XmlElement> state;
        if(file.existsAsFile())state=parseXML(file);
        if(state){
            if(state->hasAttribute("midiBindings"))foot.restore(state->getStringAttribute("midiBindings"));
            MemoryBlock data;
            if(data.fromBase64Encoding(state->getStringAttribute("amp")))
                live.restore(data);
        }
        auto* config=(allowed&&state)?state->getChildByName("DEVICESETUP"):nullptr;
        auto err=openDevices(manager,allowed,config);
        if(err.isNotEmpty()||!manager.getCurrentAudioDevice()){
            auto fallback=manager.initialise(0,2,nullptr,true);
            if(fallback.isEmpty())err="Choose your input device for guitar monitoring.";
        }
        manager.addAudioCallback(&live);manager.addChangeListener(this);
        settings.setPermission(allowed,err,config);
        settings.setVisible(!state||err.isNotEmpty()||!allowed||!manager.getCurrentAudioDevice());
        startTimerHz(18);
    }
    ~DesktopAmp()override{
        stopTimer();if(!opened)return;
        manager.removeChangeListener(this);
        manager.removeAudioCallback(&live);
        XmlElement state("RIFT");
        MemoryBlock data;live.proc.getStateInformation(data);
        state.setAttribute("amp",data.toBase64Encoding());
        state.setAttribute("midiBindings",foot.bindings());
        if(auto dev=manager.createStateXml())state.addChildElement(dev.release());
        file.getParentDirectory().createDirectory();state.writeTo(file);
        manager.closeAudioDevice();
    }
    void resized()override{
        int w=getWidth();const bool compact=w<840;
        auto strip=Rectangle<int>(10,7,w-20,32);
        devices.setBounds(strip.removeFromLeft(compact?80:138));
        practiceButton.setBounds(strip.removeFromRight(compact?192:233));
        strip.removeFromRight(18);
        monitor.setBounds(strip.removeFromRight(compact?124:145));
        updateStrip();
        panel.setBounds(0,46,w,getHeight()-46);
        tools.setBounds(panel.getBounds());
        settings.setBounds(getLocalBounds());foot.setBounds(getLocalBounds());
    }
    void paint(Graphics& g)override{
        const auto& theme=live.proc.palette();
        g.fillAll(theme.background);auto* d=manager.getCurrentAudioDevice();
        g.setColour(theme.tint(0xff56473b));g.drawVerticalLine(practiceButton.getX()-9,9,37);
        String status=uiText("Choose the guitar input and output in Audio settings","Выбери гитарный вход и выход в настройках аудио");
        if(!d&&live.practice.rate>0)status=uiText("Offline preview   /   ","Демонстрация   /   ")+String(live.practice.rate.load())+" Hz";
        if(d){
            auto s=manager.getAudioDeviceSetup();
            String in=s.inputDeviceName.isEmpty()?String("No input"):s.inputDeviceName+"   #"+String(1+d->getActiveInputChannels().findNextSetBit(0));
            status=in+String::fromUTF8("   →   ")+s.outputDeviceName+"    /    "+String(int(s.sampleRate))+" Hz    /    "+String(s.bufferSize)+" smp";
            if(d->getActiveOutputChannels().isZero())status=uiText("No output. Choose speakers in Audio Settings.","Нет выхода. Выбери выход в настройках аудио.");
            else if(d->getActiveInputChannels().isZero())status=uiText("No guitar input. Open Audio Settings.","Нет гитарного входа. Открой настройки аудио.");
            else if(!live.monitor)
                status=level>.001f?uiText("Signal detected. Enable monitor to hear the guitar.","Есть сигнал. Включи мониторинг, чтобы услышать гитару."):
                    uiText("Play a note to check input ","Сыграй ноту для проверки входа ")+String(1+d->getActiveInputChannels().findNextSetBit(0));
            else if(live.monitor&&live.proc.read(power)>.5f&&!live.proc.enabledBlock(Route::Amplifier))
                status=uiText("Amp A is bypassed. Enable it in the signal chain.","Усилитель A отключён. Включи его в цепочке.");
        }
        const int meterX=monitor.getX()-100;
        g.setColour(theme.text);g.setFont(FontOptions(14));
        g.drawFittedText(status,devices.getRight()+10,2,meterX-devices.getRight()-18,42,Justification::centredLeft,2,.8f);
        auto meter=[&](String label,float value,int y,Colour colour){
            const int x=meterX;
            g.setColour(theme.text);g.setFont(FontOptions(11,Font::bold));
            g.drawFittedText(label,x,y-4,32,16,Justification::centredLeft,1);
            const float db=Decibels::gainToDecibels(value,-60.f);
            for(int i=0;i<10;i++){
                g.setColour(db>i*6.f-60.f?(i==9?Colours::orangered:colour):theme.tint(0xff463d35));
                g.fillRoundedRectangle(float(x+32+6*i),float(y),4,8,1);
            }
        };
        meter(uiText("IN","ВХ"),level,12,theme.accent);
        const bool off=live.proc.read(power)<.5f;
        meter(off?uiText("DI","DI"):uiText("GTR","ГИТ"),guitarLevel,27,Colour(0xff91dc9f));
    }
    void practicePreview(){
        // Deterministic generated riff for --screens. No hardware or files.
        auto track=std::make_unique<practice::Track>();track->sr=48000;
        const int length=48000*16;
        track->data.resize(length);
        for(int i=0;i<length;++i){
            const auto bar=i/12000;
            float hit=bar%8==0?.9f:bar%3?.4f:.16f;
            float v=hit*std::exp(-float(i%12000)/7000)*std::sin(.036f*i);
            track->data[i]={v,v};
            auto& bin=track->peaks[i*512/length];bin=jmax(bin,std::abs(v));
        }
        live.practice.prepare(48000);
        live.monitor=true;
        monitor.setEnabled(true);monitor.setToggleState(true,dontSendNotification);
        monitor.setButtonText("MONITOR ON");
        tools.preview(std::move(track));
        auto& p=live.practice;p.player.playing=true;
        p.loop.request(practice::Action::pedal);
        float raw[1024]{},l[1024]{},r[1024]{};
        for(int block=0;block<264;++block){
            if(block==188)p.loop.request(practice::Action::pedal);
            std::fill_n(l,1024,0.f);std::fill_n(r,1024,0.f);
            p.process(raw,l,r,1024);
        }
    }
    void capture(const String& name,bool showSettings){
        if(showSettings)settings.refresh();
        settings.setVisible(showSettings);
        tools.setVisible(name.startsWith("practice"));
        if(tools.isVisible())tools.applyTheme(live.proc.palette());
        updateStrip();
        auto snap=createComponentSnapshot(getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(name));
        out.setPosition(0);out.truncate();PNGImageFormat().writeImageToStream(snap,out);
    }
};
#if JUCE_WINDOWS || JUCE_LINUX
extern "C" const unsigned char riftIconBegin[],riftIconEnd[];
#endif
class MainWindow final : public DocumentWindow {
public:
    MainWindow():DocumentWindow("RIFT",dark,DocumentWindow::allButtons){
        setUsingNativeTitleBar(true);
        auto* content=new DesktopAmp();
        int cap=990;
        if(auto* screen=Desktop::getInstance().getDisplays().getPrimaryDisplay()){
            auto area=screen->userArea;
            cap=jlimit(720,990,jmin(area.getWidth()-28,int((area.getHeight()-110)*1536./1192.)));
        }
        content->setSize(cap,roundToInt(cap*1192./1536.)+46);
        setContentOwned(content,true);
        centreWithSize(getWidth(),getHeight());setVisible(true);
       #if JUCE_WINDOWS || JUCE_LINUX
        const auto size=int(reinterpret_cast<uintptr_t>(riftIconEnd)-reinterpret_cast<uintptr_t>(riftIconBegin));
        if(auto* peer=getPeer())peer->setIcon(ImageCache::getFromMemory(riftIconBegin,size));
       #endif
#if JUCE_MAC
        juce::Component::SafePointer<DesktopAmp> target(content);
        [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL granted){
            MessageManager::callAsync([target,granted]{if(target!=nullptr)target->open(granted!=NO);});
        }];
#else
        content->open(true);
#endif
    }
    void closeButtonPressed()override{JUCEApplication::getInstance()->systemRequestedQuit();}
};
static bool checkTakes(){
    // Exercise the real callback, background writer and importer. Reference the
    // unaccompanied guitar, then add a loop, drums and backing to the monitor mix.
    auto live=std::make_unique<LiveIO>();
    auto reference=std::make_unique<LiveIO>();
    auto folder=File::getSpecialLocation(File::tempDirectory).getChildFile("RIFT-"+Uuid().toString());
    auto& p=live->practice;
    const int sr=48000;
    live->start(sr,96);reference->start(sr,96);live->monitor=reference->monitor=true;
    auto backing=std::make_unique<practice::Track>();
    backing->sr=sr;backing->data.resize(10000,{.1f,-.2f});
    p.player.load(std::move(backing));p.player.playing=true;
    *live->proc.drumPlay=true;
    p.loop.request(practice::Action::pedal);
    if(!p.recorder.start(folder,sr))return false;
    constexpr int n=997;
    float raw[n],a[n],b[n],expectedL[n],expectedR[n];
    float* mix[]={a,b};float* ref[]={expectedL,expectedR};
    std::vector<std::array<float,3>> expected;
    bool heard=false;
    for(int block=0;block<8;++block){
        if(block==2)p.loop.request(practice::Action::pedal);
        for(int i=0;i<n;++i)raw[i]=.06f*std::sin(.1f*(block*n+i));
        live->render(raw,mix,2,n);reference->render(raw,ref,2,n);
        for(int i=0;i<n;++i){
            expected.push_back({raw[i],expectedL[i],expectedR[i]});
            heard|=std::abs(a[i]-expectedL[i])>.01f;
        }
    }
    live->monitor=false;live->render(raw,mix,2,n);
    const bool stopped=!p.recorder.recording();
    p.recorder.close();
    bool ok=heard&&stopped&&p.recorder.result==practice::Recorder::ResultCode::saved;
    int mask=0;
    for(auto& file:folder.findChildFiles(File::findFiles,false,"*.wav")){
        const bool mono=file.getFileName().endsWith(" DI.wav");
        MemoryBlock bytes;practice::Track t;std::string message;
        if(!file.loadFileAsData(bytes)||!t.decode(bytes.getData(),bytes.getSize(),message)
            ||t.sr!=sr||t.data.size()!=expected.size()||
            ir::detail::read16(static_cast<const std::uint8_t*>(bytes.getData())+22)!=(mono?1:2))ok=false;
        else{
            mask|=mono?1:2;
            for(size_t i=0;i<t.data.size();++i)
                if(t.data[i].l!=expected[i][mono?0:1]||t.data[i].r!=expected[i][mono?0:2])ok=false;
        }
        file.deleteFile();
    }
    folder.deleteFile();
    return ok&&mask==3;
}
static bool checkMonitor(){
    // Exercise the standalone callback with a state saved in bypass. A DAW
    // must keep bypass, while a standalone restart waits for explicit Monitor.
    auto io=std::make_unique<LiveIO>();
    auto& p=io->proc;
    p.applyPreset(0,false);p.write(power,0,false);
    MemoryBlock state;p.getStateInformation(state);
    p.write(power,1,false);p.setStateInformation(state.getData(),int(state.getSize()));
    if(p.read(power)!=0)return false;
    io->restore(state);
    if(io->monitor||p.read(power)!=1||p.getCurrentProgram()!=0)return false;
    constexpr int n=127;
    float in[n],l[n],r[n];float* out[]={l,r};
    for(int rate:{44100,48000,96000}){
        p.applyPreset(0,false);*p.drumPlay=false;
        io->start(rate,64);
        std::fill_n(in,n,.08f);
        io->render(in,out,2,n);
        std::fill_n(in,n,0.f);
        io->render(in,out,2,n);
        if(io->inputPeak.exchange(0)<.07f||io->guitarPeak.exchange(0)!=0)return false;
        io->monitor=true;
        double xx=0,yy=0,xy=0;
        for(int b=0;b<35;b++){
            for(int i=0;i<n;i++)in[i]=.08f*std::sin((i+b*n)*.09f);
            io->render(in,out,2,n);
            for(int i=0;i<n;i++){
                if(l[i]!=r[i])return false;
                if(b>=5){xx+=in[i]*in[i];yy+=l[i]*l[i];xy+=in[i]*l[i];}
            }
        }
        // A muted or gain-only dry path must fail even at a different preset level.
        if(io->guitarPeak.exchange(0)<.04f||!(yy>0 && xy*xy<.995*xx*yy))return false;
        p.applyPreset(8,false); // audible echo and reverb
        for(int i=0;i<50;i++)io->render(in,out,2,n);
        io->monitor=false;
        std::fill_n(in,n,0.f);
        for(int i=0;i<rate/5/n;i++){
            io->render(in,out,2,n);
            if(i>4)for(int j=0;j<n;j++)if(l[j]!=0||r[j]!=0)return false;
        }
        io->guitarPeak=0;io->monitor=true;
        for(int i=0;i<rate/2/n;i++)io->render(in,out,2,n);
        if(io->guitarPeak.exchange(0)>.0001f)return false;
        io->monitor=false;*p.drumPlay=true;
        float kit=0;
        for(int i=0;i<20;i++){
            io->render(in,out,2,n);
            kit=jmax(kit,FloatVectorOperations::findMaximum(l,n));
        }
        if(kit<.001f||io->guitarPeak.exchange(0)>.0001f)return false;
    }
    return true;
}
static bool checkAudio(){
    auto session=std::make_unique<LiveIO>();
    auto& test=*session;
    float in[1024],l[1024]{},r[1024]{};
    for(int i=0;i<1024;++i)in[i]=.06f*std::sin(.1f*i);
    float* out[2]={l,r};
    // A small device callback must produce guitar output in the same block.
    for(int frames:{32,64,128}){
        test.start(48000,frames);
        test.monitor=true;test.render(in,out,2,frames);
        if(!(FloatVectorOperations::findMaximum(l,frames)>.00001f))return false;
    }
    test.start(48000,128);
    test.render(in,out,2,1024);
    if(FloatVectorOperations::findMaximum(l,1024)!=0)return false;
    test.monitor=true;test.render(in,out,2,1024);
    if(!(FloatVectorOperations::findMaximum(l,1024)>.001f&&FloatVectorOperations::findMaximum(r,1024)>.001f))return false;
    // Exercise the new routing backend from the installed app on each platform.
    auto chain=test.proc.flowSnapshot();
    const int amp=chain.find(FlowNode::Native,0,Route::Amplifier);
    if(amp<0||!chain.split(amp,amp+1)||!chain.addBlock(amp+3,Route::Amplifier,int(Head::Forge))||
       !chain.split(amp+3,amp+4)||!chain.split(chain.count,chain.count)||!test.proc.applyFlow(chain))return false;
    MemoryBlock routed;test.proc.getStateInformation(routed);
    test.proc.matrix.clear();test.restore(routed);
    if(!test.proc.matrix.active()||test.proc.flowSnapshot().count!=chain.count)return false;
    test.monitor=true;test.render(in,out,2,1024);
    if(!(FloatVectorOperations::findMaximum(l,1024)>.001f&&FloatVectorOperations::findMaximum(r,1024)>.001f))return false;
    std::puts("Nested routing and session recall passed");
    test.start(44100,256);
    *test.proc.drumPlay=true;test.render(nullptr,out,1,1024);
    if(FloatVectorOperations::findMaximum(l,1024)<.005f)return false;
    *test.proc.beat=4;*test.proc.bpm=175;*test.proc.kitVolume=66;
    auto song=test.proc.drums.song();song.enabled=true;song.follow=true;song.startBar=7;
    if(!test.proc.drums.changeSong(song))return false;
    MemoryBlock data;test.proc.getStateInformation(data);
    *test.proc.beat=1;
    test.restore(data);
    song.follow=false;
    if(SongData::pack(test.proc.drums.song())!=SongData::pack(song))return false;
    if(test.proc.drumPlay->get()||test.proc.beat->getIndex()!=4||test.proc.bpm->get()!=175||test.proc.kitVolume->get()!=66)return false;
    test.proc.setStateInformation(data.getData(),8+4*Processor::legacyCount);
    return test.proc.beat->getIndex()==0&&test.proc.bpm->get()==120;
}
class Application final : public JUCEApplication {
    std::unique_ptr<MainWindow> window;
public:
    const String getApplicationName()override{return "RIFT";}
    const String getApplicationVersion()override{return "0.23.0";}
    bool moreThanOneInstanceAllowed()override{return false;}
    void initialise(const String& args)override{
        if(args.contains("--self-test")){
            std::puts("Testing device callbacks and session recall");std::fflush(stdout);
            if(!checkAudio())setApplicationReturnValue(2);
            else if(!checkMonitor()){std::puts("Monitor and bypass checks failed");setApplicationReturnValue(5);}
            else if(!checkTakes()){std::puts("WAV take comparison failed");setApplicationReturnValue(4);}
            else {
                std::puts("DI and wet WAVs match their sources. Creating desktop editor");std::fflush(stdout);
                auto preview=std::make_unique<DesktopAmp>();
                std::puts("Rendering desktop editor");std::fflush(stdout);
                auto im=preview->createComponentSnapshot(preview->getLocalBounds());
                if(!im.isValid())setApplicationReturnValue(3);
                std::puts("Closing desktop editor");std::fflush(stdout);
            }
            std::puts("Self-test finished");std::fflush(stdout);
            quit();return;
        }
        if(args.contains("--screens")){
            auto app=std::make_unique<DesktopAmp>();
            app->capture("standalone.png",false);app->capture("devices.png",true);
            app->practicePreview();
            app->capture("practice.png",false);
            app->setSize(720,605);
            app->capture("practice-small.png",false);
            quit();return;
        }
        window=std::make_unique<MainWindow>();
    }
    void shutdown()override{window.reset();}
};
}
START_JUCE_APPLICATION(rift::Application)
