#include "../Source/ParallelRig.h"
#include <iostream>

namespace rift {
struct Processor {
    ParallelRig parallel;
    int currentHead()const{return 2;}
    Route chain{Route::standard,0,true};
    Route route()const{return chain;}
    float read(int i)const{return preset(3)[i];}
    int getLatencySamples()const{return 48;}
    int edits=0;
    void dirty(){++edits;}
};
}
#include "../Source/ParallelView.h"

#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)

int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    using namespace rift;
    Processor p;
    ParallelView v(p);
    auto click=[&](const char* id){
        auto* b=dynamic_cast<juce::TextButton*>(v.findChildWithID(id));
        if(!b||!b->isVisible()||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto choose=[&](const char* id,int n){
        auto* c=dynamic_cast<juce::ComboBox*>(v.findChildWithID(id));
        if(!c||!c->isVisible()||!c->isEnabled())return false;
        c->setSelectedId(n,juce::sendNotificationSync);return true;
    };
    auto set=[&](const char* id,float x){
        auto* s=dynamic_cast<juce::Slider*>(v.findChildWithID(id));
        if(!s||!s->isVisible()||!s->isEnabled())return false;
        s->setValue(x,juce::sendNotificationSync);return true;
    };
    auto state=[&]{return p.parallel.settings();};
    for(int w:{720,990,1536}){
        int h=w==720?559:w==990?768:1192;
        v.setSize(w,h);
        auto scale=std::min((w-20.f)/960,(h-16.f)/700);
        auto block=[&](int i){
            return juce::Point<float>(w*.5f+(65+75.5f*i-480)*scale,h*.5f+(392-350)*scale);
        };
        auto event=[&](juce::Point<float> pt){
            auto t=juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pt,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&v,&v,t,pt,t,1,false);
        };
        auto select=[&](int i){auto e=event(block(i));v.mouseDown(e);v.mouseUp(e);};
        auto drag=[&](int i,int j){
            auto e=event(block(i)),end=e.withNewPosition(block(j));
            v.mouseDown(e);v.mouseDrag(end);v.mouseUp(end);
        };
        CHECK(p.parallel.configure(ParallelState{}));
        v.open();select(6);CHECK(v.isVisible());
        CHECK(click("parallelOn")&&p.parallel.enabled());
        CHECK(set("panA",-30)&&set("panB",45)&&set("parallelBlend",39));
        CHECK(state().panA==-30&&state().panB==45&&state().blend==39);
        CHECK(set("laneB-gain",8.5f)&&std::abs(state().values[gain]-8.5f)<.001f);
        for(int i=0;i<Theme::count;i++){
            v.applyTheme(Theme::get(i));
            auto image=v.createComponentSnapshot(v.getLocalBounds());
            auto name="build-out/parallel-"+juce::String(w)+"-"+juce::String(i)+".png";
            juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(name));
            stream.setPosition(0);stream.truncate();
            CHECK(juce::PNGImageFormat().writeImageToStream(image,stream));
        }
        CHECK(click("Solo B")&&state().solo==2&&!set("parallelBlend",0));
        CHECK(click("Solo A")&&state().solo==1);
        CHECK(click("Solo A")&&state().solo==0);
        CHECK(click("Invert B")&&state().invert);
        for(int i=0;i<factory::size;i++)CHECK(choose("presetB",i+1)&&state().values==factory::tone(i)&&state().head==factory::head(i));
        CHECK(choose("headB",2)&&state().head==1);
        CHECK(choose("channelB",2)&&state().values[channel]==1);
        CHECK(choose("cabB",3)&&state().values[cabType]==2);
        CHECK(click("Copy A")&&state().head==2&&state().values==preset(3));
        for(int i=0;i<12;i++){
            select(i);bool on=state().active(i);
            CHECK(click("Bypass")&&state().active(i)!=on);
            CHECK(v.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&state().active(i)==on);
        }
        CHECK(!click("Later"));drag(11,0);CHECK(state().route.order[0]==11);
        CHECK(!click("Earlier")&&click("Later")&&state().route.order[1]==11);
        CHECK(click("Reset order")&&state().route.order==Route::standard);
        drag(7,4);CHECK(state().route.order[4]==7);
        juce::MemoryBlock saved;
        {juce::MemoryOutputStream s(saved,false);p.parallel.write(s);s.writeInt(7);}
        CHECK(click("Done")&&!v.isVisible());
        CHECK(p.parallel.configure(ParallelState{}));
        juce::MemoryInputStream in(saved,false);
        p.parallel.restore(&in);
        CHECK(in.readInt()==7&&state().route.order[4]==7&&state().invert&&state().values==preset(3));
        juce::MemoryInputStream bad(saved.getData(),saved.getSize()-5,false);
        p.parallel.restore(&bad);
        CHECK(!state().on&&state().route.order==Route::standard);
        v.open();
        CHECK(v.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!v.isVisible());
    }
    CHECK(p.edits>0);
    std::cout<<"Parallel rig mixer, block editor, state, gestures and 12 renders OK\n";
}
