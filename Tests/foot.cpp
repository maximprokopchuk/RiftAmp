#include "../Source/FootControl.h"
#include <iostream>
using namespace juce;
int main(){
    ScopedJuceInitialiser_GUI gui;
    rift::FootControl foot;
    int actions=0,last=0;
    foot.action=[&](int n,int value){++actions;last=1000*n+value;};
    for(int v:{0,64,127,0,127,0})foot.receive(MidiMessage::controllerEvent(1,24,v));
    foot.drain();if(actions!=2||last!=24127)return 1;
    foot.receive(MidiMessage::programChange(5,8));foot.drain();if(actions!=3||last!=-992)return 2;
    for(int i=0;i<1000;++i)foot.receive(MidiMessage::controllerEvent(11,11,i%128));
    foot.drain();if(actions!=130)return 3;
    foot.receive(MidiMessage::controllerEvent(1,11,101));foot.drain();if(last!=11101)return 4;
    foot.setSize(990,814);
    auto img=foot.createComponentSnapshot(foot.getLocalBounds());
    FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/midi.png"));
    out.setPosition(0);out.truncate();PNGImageFormat().writeImageToStream(img,out);
    std::cout<<"Program change, expression, momentary CC, overflow and recovery OK\n";
}
