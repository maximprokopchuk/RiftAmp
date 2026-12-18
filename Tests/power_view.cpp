#include "../Source/Rift.cpp"
#include "../Source/PowerView.h"
#include <iostream>

#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)
int main(){
    using namespace juce;
    using Bank=rift::PowerParameters;
    ScopedJuceInitialiser_GUI gui;
    rift::Processor p;
    Bank bank;bank.attach(p,"Test");
    rift::PowerView view(p,bank);
    auto click=[&](String id){
        auto* button=dynamic_cast<TextButton*>(view.findChildWithID(id));
        if(!button||!button->isVisible()||!button->isEnabled())return false;
        button->onClick();return true;
    };
    auto capture=[&](String name){
        auto im=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile("build-out/"+name+".png"));
        stream.setPosition(0);stream.truncate();
        return PNGImageFormat().writeImageToStream(im,stream);
    };
    for(int w:{720,990,1536}){
        int h=w==720?559:w==990?768:1190;
        view.setSize(w,h);
        auto scale=std::min((w-18.f)/960,(h-14.f)/674);
        auto pos=[&](float x,float y){return Point<float>(w*.5f+(x-480)*scale,h*.5f+(y-337)*scale);};
        auto drag=[&](float sx,float sy,float tx,float ty){
            auto a=pos(sx,sy);
            auto t=Time::getCurrentTime();
            auto e=MouseEvent(Desktop::getInstance().getMainMouseSource(),a,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,a,t,1,true);
            view.mouseDown(e);
            auto moved=e.withNewPosition(pos(tx,ty));view.mouseDrag(moved);view.mouseUp(moved);
        };
        view.applyTheme(rift::Theme::get(w==720?1:0));
        view.open();CHECK(view.isVisible());
        CHECK(click("powerOption1")&&bank.snapshot().tube==1);
        CHECK(capture("power-"+String(w)));
        CHECK(click("micPage"));
        CHECK(click("powerOption4")&&bank.snapshot().voice==2);
        drag(179,271,121,333);
        drag(365,271,310,380);
        auto snap=bank.snapshot();
        CHECK(snap.dynamicPosition>65&&snap.dynamicPosition<66);
        CHECK(snap.dynamicDistance>16&&snap.dynamicDistance<17);
        CHECK(snap.ribbonPosition>25&&snap.ribbonPosition<27);
        CHECK(snap.ribbonDistance>26&&snap.ribbonDistance<27);
        CHECK(capture("mics-"+String(w)));
        MemoryBlock data;
        {MemoryOutputStream state(data,false);bank.write(state);}
        CHECK(int(data.getSize())==Bank::stateBytes);
        CHECK(click("resetPower")&&bank.snapshot().tube==1&&bank.snapshot().voice==0);
        MemoryInputStream stream(data,false);
        CHECK(bank.restore(&stream));
        CHECK(bank.snapshot().dynamicPosition==snap.dynamicPosition&&bank.snapshot().voice==2);
        for(int n=0;n<Bank::stateBytes;++n){
            MemoryInputStream partial(data.getData(),n,false);
            CHECK(!bank.restore(&partial)&&bank.snapshot().tube==0);
        }
        CHECK(bank.snapshot().sameMics(rift::PowerSettings{}));
        CHECK(click("powerOption2")&&p.read(rift::cabType)==2);
        CHECK(click("powerPage"));CHECK(click("resetPower"));CHECK(click("closePower"));
        CHECK(!view.isVisible());
        view.open(1);
        CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&!view.isVisible());
    }
    std::cout<<"Power controls, state, draggable mics and six scalable renders OK\n";
}
