#include "../Source/Rift.cpp"
#include "../Source/PowerView.h"
#include <iostream>

#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)
int main(){
    using namespace juce;
    using Bank=rift::PowerParameters;
    using Studio=rift::StudioParameters;
    ScopedJuceInitialiser_GUI gui;
    rift::Processor p;
    auto& bank=p.powerStage;
    auto set=[&](int i,float v){
        auto* param=bank.studio.values[i];
        param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    CHECK(Bank::stateBytes==48);
    for(auto* param:bank.studio.values)CHECK(param&&param->getVersionHint()==9);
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
        CHECK(click("micType2")&&bank.snapshot().studio.micA==2);
        CHECK(click("micType7")&&bank.snapshot().studio.micB==3);
        CHECK(capture("mics-"+String(w)));
        set(Studio::Early,39);set(Studio::Size,7);
        set(Studio::Ambience,24);set(Studio::Damping,44);
        CHECK(click("roomPage"));CHECK(capture("room-"+String(w)));
        set(Studio::Grid,47);set(Studio::Supply,38);set(Studio::Recovery,100);set(Studio::Iron,42);
        CHECK(click("ironPage"));CHECK(capture("iron-"+String(w)));
        MemoryBlock studio;
        {MemoryOutputStream state(studio,false);bank.studio.write(state);}
        CHECK(int(studio.getSize())==Studio::stateBytes);
        CHECK(click("resetPower")&&bank.snapshot().studio.iron==0&&bank.snapshot().studio.early==39);
        CHECK(click("roomPage"));
        CHECK(click("resetPower")&&bank.snapshot().studio.early==0&&bank.snapshot().studio.micA==2);
        MemoryInputStream input(studio,false);
        CHECK(bank.studio.restore(&input));
        CHECK(bank.snapshot().studio.early==39&&bank.snapshot().studio.ambience==24);
        CHECK(bank.snapshot().studio.size==7&&bank.snapshot().studio.damping==44);
        CHECK(bank.snapshot().studio.iron==42&&bank.snapshot().studio.grid==47);
        CHECK(bank.snapshot().studio.supply==38&&bank.snapshot().studio.recovery==100);
        for(int n=0;n<Studio::stateBytes;++n){
            MemoryInputStream part(studio.getData(),n,false);
            CHECK(!bank.studio.restore(&part)&&part.getPosition()==0);
            CHECK(bank.snapshot().studio.micA==0&&bank.snapshot().studio.early==0);
        }
        CHECK(click("micPage"));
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
    std::cout<<"Power controls, state, draggable mics and scalable renders OK\n";
}
