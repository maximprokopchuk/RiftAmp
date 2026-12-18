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
    juce::Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(616,467);}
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
    FootControl(){
        setComponentID("midi");setWantsKeyboardFocus(true);
        for(auto* c:{&ports,&channel}){
            addAndMakeVisible(c);c->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff141414));
        }
        for(auto* b:{&done,&scan}){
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
        if(event.key!=-1&&event.key!=11&&(event.key<20||event.key>30))return;
        auto slot=queue.write(1);
        if(slot.blockSize1)slots[size_t(slot.startIndex1)]=event;else overrun=true;
    }
    void drain(){
        if(!queue.getNumReady())return;
        auto batch=queue.read(queue.getNumReady());
        batch.forEach([this](int i){
            const auto event=slots[size_t(i)];
            if(event.key>=20){
                bool held=down[size_t(event.key)];
                down[size_t(event.key)]=event.value>=64;
                if(held||event.value<64)return;
            }
            if(action)action(event.key,event.value);
            status=event.key<0?"Program "+juce::String(event.value+1):"CC "+juce::String(event.key)+"   /   "+juce::String(event.value);
        });
        if(overrun.exchange(false)){down.fill(false);status="MIDI queue full. Some messages were skipped.";}
        if(isVisible())repaint();
    }
    void open(){refresh();setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();}
    bool keyPressed(const juce::KeyPress& k)override{
        if(k!=juce::KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void resized()override{
        auto b=card();
        auto put=[&](auto& c,int x,int y,int w){c.setBounds(b.getX()+x,b.getY()+y,w,35);};
        put(done,499,20,90);put(scan,499,76,90);put(ports,27,76,298);put(channel,336,76,152);
    }
    void paint(juce::Graphics& g)override{
        using namespace juce;
        auto b=card();g.fillAll(Colour(0xc0000000));g.setColour(Colour(0xff201e1c));g.fillRoundedRectangle(b.toFloat(),14);
        g.setOrigin(b.getPosition());Colour gold(0xffffaf59);
        g.setColour(gold);g.setFont(FontOptions(20,Font::bold));g.drawText("MIDI   /   FOOT CONTROL",27,20,410,35,Justification::centredLeft);
        const char* text[]={"PC    Factory preset","CC 11    Expression","CC 20    Boost","CC 21    Delay","CC 22    Reverb","CC 23    Chorus","CC 24    Drums","CC 25    A / B","CC 26    Previous preset","CC 27    Next preset","CC 28    Loop / Overdub","CC 29    Stop loop","CC 30    Resume loop"};
        g.setFont(FontOptions(16));
        for(int i=0;i<13;++i){
            int x=27+282*(i/7),y=131+(i%7)*32;
            g.setColour(Colour(0xffede2d7));g.drawText(text[i],x,y,273,30,Justification::centredLeft);
        }
        g.setFont(FontOptions(14));g.setColour(Colour(0xffb5ada4));
        g.drawText("Use momentary switches. Send 127 to press and 0 to release.",27,365,555,30,Justification::centredLeft);
        g.setColour(gold);g.drawFittedText(status,27,399,555,43,Justification::centredLeft,2);
    }
};
}
