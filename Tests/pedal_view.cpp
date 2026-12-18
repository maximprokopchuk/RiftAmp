#include "../Source/PedalView.h"
#include <iostream>

#define CHECK(q) do{if(!(q)){std::cerr<<"Failed at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    using P=rift::Pedal;
    rift::PedalRack rack;
    rift::PedalView view(rack);
    int changes=0;view.changed=[&]{++changes;};
    auto button=[&](const char* id){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(id));
        if(!b||!b->isEnabled()||!b->isVisible())return false;
        b->onClick();return true;
    };
    auto save=[&](juce::String key){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/pedals-"+key+".png"));
        stream.setPosition(0);stream.truncate();
        return juce::PNGImageFormat().writeImageToStream(image,stream);
    };
    for(int width:{720,990,1536}){
        int height=width==720?559:width==990?768:1192;
        float scale=std::min(width/990.f,height/768.f);
        auto event=[&](float x,float y){
            juce::Point<float> pt{width*.5f+(x-495)*scale,height*.5f+(y-384)*scale};
            auto t=juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pt,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,pt,t,1,false);
        };
        auto click=[&](float x,float y){
            auto e=event(x,y);view.mouseDown(e);view.mouseUp(e);
        };
        auto add=[&](P::Type type){click(131,144.f+44*type);};
        auto select=[&](int row){click(400,144.f+44*row);};
        auto move=[&](int from,int to){
            auto e=event(400,144.f+44*from);
            auto end=e.withNewPosition(event(400,144.f+44*to).position);
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        rack.set({});view.setSize(width,height);view.open();
        CHECK(button("PRE")&&view.isVisible());
        CHECK(!button("Remove")&&!button("Duplicate"));
        if(width==990)CHECK(save("empty"));
        add(P::Gate);add(P::Moss);add(P::Razor);add(P::Harmony);
        CHECK(button("POST"));add(P::Tape);add(P::Shimmer);add(P::Limiter);
        auto b=rack.board();CHECK(b.count==7&&b.split==4&&b.slots[5].type==P::Shimmer);
        select(1);CHECK(save(juce::String(width)));
        if(width==990){
            select(6);CHECK(save("halo"));select(5);CHECK(save("spool"));select(1);
        }
        click(750,542);CHECK(!rack.board().slots[1].enabled);
        click(509,188);CHECK(rack.board().slots[1].enabled);
        CHECK(button("Duplicate")&&rack.board().slots[2].type==P::Moss);
        auto* dial=dynamic_cast<juce::Slider*>(view.findChildWithID("dial0"));CHECK(dial);
        dial->setValue(73,juce::sendNotificationSync);
        b=rack.board();CHECK(b.slots[2].value[0]==73&&b.slots[1].value[0]==23);
        CHECK(button("Earlier")&&rack.board().slots[1].value[0]==73);
        CHECK(button("Later")&&button("Move to POST")&&rack.board().slots[7].value[0]==73);
        CHECK(button("Remove")&&rack.board().count==7);
        move(0,7);b=rack.board();CHECK(b.split==3&&b.slots[6].type==P::Gate);
        move(7,0);b=rack.board();CHECK(b.split==4&&b.slots[0].type==P::Gate);
        move(0,4);b=rack.board();CHECK(b.split==3&&b.slots[3].type==P::Gate);
        move(4,3);b=rack.board();CHECK(b.split==4&&b.slots[3].type==P::Gate);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&!rack.board().slots[3].enabled);
        for(int i=0;i<6;++i)add(P::Tape);
        CHECK(rack.board().count==12&&!button("Duplicate"));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
        view.open();CHECK(button("Close")&&!view.isVisible());
        if(width==990){
            rack.set({});view.open();CHECK(button("PRE"));
            for(int i=0;i<P::types;++i){
                add(P::Type(i));CHECK(rack.board().slots[0].type==i);
                CHECK(save("model-"+juce::String(i)));CHECK(button("Remove"));
            }
            view.setVisible(false);
        }
    }
    juce::MemoryBlock bytes;
    juce::MemoryOutputStream out(bytes,false);
    rift::PedalBoard session;
    CHECK(session.add(P::Compressor,false)&&session.add(P::Tape,true));
    session.slots[0].adjust(1,2.4f);
    CHECK(rack.set(session));rack.write(out);out.flush();CHECK(bytes.getSize()==348);
    juce::MemoryInputStream input(bytes,false);
    rift::PedalRack restored;CHECK(restored.restore(&input)&&input.getNumBytesRemaining()==0);
    CHECK(restored.board().slots[0].value[1]==2.4f&&restored.board().split==1);
    CHECK(changes>70);std::cout<<"Pedal edits, drag routing, state, limits and renders passed\n";
}
