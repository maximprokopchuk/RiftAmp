#include "../Source/ChainView.h"
#include <iostream>

#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)

int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    rift::ChainView view;
    std::array<int,12> original{0,1,2,3,4,5,6,7,8,9,10,11},order=original;
    std::array<bool,12> active{true,false,false,false,false,true,true,true,true,false,false,true};
    int edits=0,edited=-1,moves=0;
    view.readOrder=[&]{return order;};
    view.moveBlock=[&](int from,int to){
        int value=order.at(from);
        for(int i=from;i!=to;i+=from<to?1:-1)order.at(i)=order.at(i+(from<to?1:-1));
        order.at(to)=value;
        ++moves;
    };
    view.active=[&](int id){return active.at(id);};
    view.toggle=[&](int id){active.at(id)=!active.at(id);};
    view.edit=[&](int id){edited=id;++edits;};
    view.reset=[&]{order=original;};
    auto click=[&](const char* name){
        auto* button=dynamic_cast<juce::TextButton*>(view.findChildWithID(name));
        if(!button||!button->isVisible()||!button->isEnabled())return false;
        button->onClick();return true;
    };
    for(int w:{720,990,1536}){
        int h=w==720?525:w==990?722:1120;
        view.setSize(w,h);
        auto scale=std::min((w-20.f)/960,(h-16.f)/626);
        auto block=[&](int i){
            int row=i/4,col=row==1?3-i%4:i%4;
            return juce::Point<float>(w*.5f+(168+208*col-480)*scale,h*.5f+(154.5f+143*row-313)*scale);
        };
        auto event=[&](juce::Point<float> p,int count=1){
            auto t=juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),p,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,p,t,count,false);
        };
        auto select=[&](int i){auto e=event(block(i));view.mouseDown(e);view.mouseUp(e);};
        auto drag=[&](int i,int j){
            auto e=event(block(i)),end=e.withNewPosition(block(j));
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        view.open();CHECK(view.isVisible());
        select(6);
        for(int theme=0;theme<rift::Theme::count;theme++){
            view.applyTheme(rift::Theme::get(theme));
            auto image=view.createComponentSnapshot(view.getLocalBounds());
            auto name="build-out/chain-"+juce::String(w)+"-"+juce::String(theme)+".png";
            juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(name));
            stream.setPosition(0);stream.truncate();
            CHECK(juce::PNGImageFormat().writeImageToStream(image,stream));
        }
        CHECK(!click("resetOrder"));
        select(0);CHECK(!click("earlier"));
        const int before=moves;
        drag(0,11);CHECK(moves==before+1&&order[11]==0&&order[0]==1);
        CHECK(!click("later"));
        CHECK(click("earlier")&&order[10]==0);
        CHECK(click("later")&&order[11]==0);
        CHECK(click("bypass")&&!active[0]);
        CHECK(click("bypass")&&active[0]);
        CHECK(click("resetOrder")&&order==original);
        auto power=event(block(5).translated(63*scale,-34*scale));
        view.mouseDown(power);view.mouseUp(power);
        CHECK(!active[5]);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&active[5]);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::rightKey))&&order[6]==5);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::leftKey))&&order==original);
        drag(9,4);CHECK(order[4]==9);
        CHECK(click("edit")&&edited==9&&!view.isVisible());
        view.open();CHECK(click("resetOrder"));
        auto e=event(block(3));
        view.mouseDown(e);view.mouseDrag(e.withNewPosition(block(8)));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&view.isVisible());
        view.mouseUp(e.withNewPosition(block(8)));CHECK(order==original);
        view.mouseDown(e);view.mouseDrag(e.withNewPosition(block(8)));
        std::swap(order[1],order[5]);
        const int m=moves;
        view.mouseUp(e.withNewPosition(block(8)));CHECK(m==moves);
        CHECK(click("resetOrder")&&order==original);
        view.mouseDown(e);view.mouseDrag(e.withNewPosition(juce::Point<float>(3,3)));
        view.mouseUp(e.withNewPosition(juce::Point<float>(3,3)));CHECK(order==original);
        select(1);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::downKey)));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::upKey)));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::returnKey))&&edited==1&&!view.isVisible());
        view.open();
        auto dbl=event(block(7),2);
        view.mouseDown(dbl);view.mouseUp(dbl);
        CHECK(edited==7&&!view.isVisible());
        view.open();CHECK(click("closeChain")&&!view.isVisible());
        order[0]=-1;view.open();CHECK(!click("later"));
        CHECK(click("resetOrder")&&order==original);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
    }
    CHECK(edits==9);
    std::cout<<"Chain gestures, key commands, actions, external state and 12 renders OK\n";
}
