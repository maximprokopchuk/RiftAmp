#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <functional>
namespace rift {
// A single enabled input feeds a bounded queue. UI and processor callbacks
// run on the message thread, never on a MIDI or audio callback thread.
class FootControl final:public juce::Component,private juce::MidiInputCallback,private juce::Timer {
    struct Event{int key,value;};
    std::array<Event,128> slots{};
    juce::AbstractFifo queue{int(slots.size())};
    std::atomic<int> selectedChannel{0};
    std::atomic<bool> overrun{false};
    std::unique_ptr<juce::MidiInput> device;
    juce::Array<juce::MidiDeviceInfo> available;
    juce::ComboBox ports,channel;
    juce::TextButton done{"Done"},scan{"Rescan"};
    juce::String status="Select a MIDI input. Only one device can be active.";
    std::array<bool,128> down{};
    juce::ComboBox targets;
    juce::TextButton learn{"Learn"},remove{"Unmap"},defaults{"Defaults"};
    std::array<int,120> mapping{};
    int learning=-1;
    static constexpr int keys[]={11,20,21,22,23,24,26,27,28,29,30,31,32,33,34,35,36,37,38,39};
    static constexpr const char* labels[]={"Expression","Boost","Delay","Reverb","Chorus","Drums","Preset back","Next preset","Loop pedal","Stop loop","Resume loop","Scene 1","Scene 2","Scene 3","Scene 4","Previous song","Next song","Amp gain","Output level","Drum level"};
    static bool continuous(int key){return key==11||key>=37;}
    static bool known(int key){
        for(int k:keys)if(k==key)return true;
        return false;
    }
    void resetMapping(){
        mapping.fill(0);down.fill(false);learning=-1;
        for(int key:keys)if(key<=30)mapping[key]=key;
    }
    void unmap(int key){for(auto& it:mapping)if(it==key)it=0;}
    void cancel(){learning=-1;learn.setButtonText("Learn");}
    juce::Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(680,538);}
    void disconnect(){
        if(device){device->stop();device.reset();}
        queue.reset();down.fill(false);
    }
    void refresh(){
        available=juce::MidiInput::getAvailableDevices();
        auto id=device?device->getIdentifier():juce::String{};
        ports.clear(juce::dontSendNotification);
        ports.addItem("Off",1);
        int selected=1;
        for(int i=0;i<available.size();++i){
            ports.addItem(available[i].name,i+2);
            if(id==available[i].identifier)selected=i+2;
        }
        if(selected==1){
            disconnect();
            status=available.isEmpty()?"No MIDI devices. Connect a controller, then click Rescan.":"Choose a foot controller to enable MIDI.";
        }
        ports.setSelectedId(selected,juce::dontSendNotification);
        repaint();
    }
    void connect(){
        const int i=ports.getSelectedId()-2;
        disconnect();
        if(juce::isPositiveAndBelow(i,available.size())){
            device=juce::MidiInput::openDevice(available[i].identifier,this);
            if(device){device->start();status="Listening on "+device->getName();}
            else{ports.setSelectedId(1,juce::dontSendNotification);status="Could not open this MIDI input.";}
        }else status="MIDI is off.";
        repaint();
    }
    void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& msg)override{receive(msg);}
    void timerCallback()override{drain();}
public:
    std::function<void(int,int)> action;
    int assigned(int actionID)const{
        for(int cc=0;cc<120;cc++)if(mapping[cc]==actionID)return cc;
        return -1;
    }
    bool beginLearn(int actionID){
        if(!known(actionID))return false;
        learning=actionID;learn.setButtonText("Cancel");
        status="Move a pedal or press a footswitch to assign "+targets.getText()+".";
        repaint();return true;
    }
    juce::String bindings()const{
        juce::StringArray pairs;
        for(int cc=0;cc<120;cc++)if(mapping[cc])pairs.add(juce::String(cc)+"="+juce::String(mapping[cc]));
        return pairs.joinIntoString(",");
    }
    void restore(const juce::String& text){
        if(text.length()>1024)return;
        auto next=mapping;next.fill(0);
        for(auto pair:juce::StringArray::fromTokens(text,",","")){
            if(pair.isEmpty())continue;
            int cc=pair.upToFirstOccurrenceOf("=",false,false).getIntValue();
            int key=pair.fromFirstOccurrenceOf("=",false,false).getIntValue();
            if(!juce::isPositiveAndBelow(cc,120)||next[cc]||
               pair!=juce::String(cc)+"="+juce::String(key))return;
            // A saved map can bind the retired comparison action to any CC.
            if(key==25)continue;
            if(!known(key))return;
            for(auto v:next)if(v==key)return;
            next[cc]=key;
        }
        mapping=next;cancel();down.fill(false);
    }
    FootControl(){
        resetMapping();
        for(size_t i=0;i<std::size(keys);++i)targets.addItem(labels[i],keys[i]);
        targets.setComponentID("target");targets.setSelectedId(11,juce::dontSendNotification);
        targets.onChange=[this]{cancel();status="Click Learn, then move your controller.";repaint();};
        learn.onClick=[this]{
            if(learning<0)beginLearn(targets.getSelectedId());
            else{cancel();status="Assignment cancelled.";repaint();}
        };
        remove.onClick=[this]{unmap(targets.getSelectedId());cancel();status="Assignment removed.";repaint();};
        defaults.onClick=[this]{resetMapping();cancel();status="Default assignments restored.";repaint();};
        setComponentID("midi");setWantsKeyboardFocus(true);
        for(auto* c:{&ports,&channel,&targets}){
            addAndMakeVisible(c);c->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff141414));
        }
        for(auto* b:{&done,&scan,&learn,&remove,&defaults}){
            addAndMakeVisible(b);b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff4b3929));
        }
        done.onClick=[this]{setVisible(false);};
        scan.onClick=[this]{refresh();};
        channel.addItem("All channels",1);
        for(int i=1;i<=16;++i)channel.addItem("Channel "+juce::String(i),i+1);
        channel.setSelectedId(1,juce::dontSendNotification);
        channel.onChange=[this]{selectedChannel=channel.getSelectedId()-1;down.fill(false);};
        ports.onChange=[this]{connect();};
        startTimerHz(90);
    }
    ~FootControl()override{stopTimer();disconnect();}
    void receive(const juce::MidiMessage& msg)noexcept{
        const int ch=selectedChannel.load(std::memory_order_relaxed);
        if(ch&&msg.getChannel()!=ch)return;
        if(!msg.isController()&&!msg.isProgramChange())return;
        Event event=msg.isProgramChange()?Event{-1,msg.getProgramChangeNumber()}:Event{msg.getControllerNumber(),msg.getControllerValue()};
        if(event.key>=120)return;
        auto slot=queue.write(1);
        if(slot.blockSize1)slots[size_t(slot.startIndex1)]=event;else overrun=true;
    }
    void drain(){
        if(!queue.getNumReady())return;
        auto batch=queue.read(queue.getNumReady());
        batch.forEach([this](int i){
            const auto event=slots[size_t(i)];
            if(event.key<0){if(learning<0&&action)action(-1,event.value);return;}
            int cc=event.key;
            if(learning>=0){
                if(!continuous(learning)&&event.value<64)return;
                unmap(learning);mapping[cc]=learning;down[cc]=event.value>=64;
                status=targets.getText()+" assigned to CC "+juce::String(cc)+".";cancel();return;
            }
            const auto key=mapping[cc];
            if(!key)return;
            if(!continuous(key)){
                bool held=down[cc];down[cc]=event.value>=64;
                if(held||event.value<64)return;
            }
            if(action)action(key,event.value);
            status="CC "+juce::String(cc)+"   /   "+juce::String(event.value);
        });
        if(overrun.exchange(false)){down.fill(false);status="MIDI queue full. Some messages were skipped.";}
        if(isVisible())repaint();
    }
    void visibilityChanged()override{if(!isVisible())cancel();}
    void open(){refresh();setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();}
    bool keyPressed(const juce::KeyPress& k)override{
        if(k!=juce::KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void resized()override{
        auto b=card();
        auto put=[&](auto& c,int x,int y,int w){c.setBounds(b.getX()+x,b.getY()+y,w,35);};
        put(done,562,17,90);put(scan,562,64,90);put(ports,27,64,333);put(channel,371,64,180);
        put(targets,27,111,250);put(learn,288,111,110);put(remove,408,111,109);put(defaults,528,111,124);
    }
    void paint(juce::Graphics& g)override{
        using namespace juce;
        auto b=card();g.fillAll(Colour(0xc0000000));g.setColour(Colour(0xff201e1c));g.fillRoundedRectangle(b.toFloat(),14);
        g.setOrigin(b.getPosition());Colour gold(0xffffaf59);
        g.setColour(gold);g.setFont(FontOptions(20,Font::bold));g.drawText("MIDI   /   LEARN",27,20,410,35,Justification::centredLeft);
        for(int i=0;i<int(std::size(keys));i++){
            int x=27+211*(i/7),y=170+(i%7)*35;
            const int cc=assigned(keys[i]);
            g.setColour(Colour(0xff151619));g.fillRoundedRectangle(float(x),float(y),199,30,5);
            g.setColour(learning==keys[i]?gold:Colour(0xffe6e5e3));g.setFont(FontOptions(14));
            g.drawText(labels[i],x+10,y,119,30,Justification::centredLeft);
            g.setColour(cc<0?Colour(0xff878482):gold);
            g.drawText(cc<0?"--":"CC "+String(cc),x+123,y,65,30,Justification::centredRight);
        }
        g.setFont(FontOptions(14));g.setColour(Colour(0xffb5ada4));
        g.drawText("Program Change selects a preset. Send 127 to press and 0 to release a switch.",27,422,628,28,Justification::centredLeft);
        g.drawText("Use CC 0-119. A new assignment replaces the old one for that control and action.",27,446,628,28,Justification::centredLeft);
        g.setColour(gold);g.drawFittedText(status,27,478,628,43,Justification::centredLeft,2);
    }
};
}
