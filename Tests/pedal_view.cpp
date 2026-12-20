#include "../Source/PedalView.h"
#include <iostream>

#define CHECK(q) do{if(!(q)){std::cerr<<"Failed at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    using P=rift::Pedal;
    rift::PedalRack rack;
    rift::PedalView view(rack);
    int changes=0;view.changed=[&]{++changes;};
    auto button=[&](juce::String id){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(id));
        if(!b||!b->isEnabled()||!b->isVisible()||!view.getLocalBounds().contains(b->getBounds()))return false;
        b->onClick();return true;
    };
    auto label=[&](juce::String id){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(id));
        return b&&b->isVisible()?b->getButtonText():juce::String();
    };
    auto escape=[&]{return view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));};
    auto save=[&](juce::String key){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/pedals-"+key+".png"));
        stream.setPosition(0);stream.truncate();
        return juce::PNGImageFormat().writeImageToStream(image,stream);
    };
    std::array<std::array<float,4>,12> settings{};
    std::array<bool,12> enabled{};
    int applied=-1,modified=-1;
    view.readEffect=[&](int block,int n){return settings.at(block).at(n);};
    view.writeEffect=[&](int block,int n,float value){settings.at(block).at(n)=value;modified=block;};
    view.applyEffect=[&](int block,const std::array<float,4>& values){settings.at(block)=values;applied=block;};
    view.effectEnabled=[&](int block){return enabled.at(block);};
    view.toggleEffect=[&](int block){enabled.at(block)=!enabled.at(block);};
    const bool originalLanguage=rift::uiRussian();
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
        auto add=[&](P::Type type,bool post=false){
            return button(post?"POST":"PRE")&&button("model"+juce::String(int(type)))&&button("Add");
        };
        auto select=[&](int row){click(160,183.f+40*row);};
        auto move=[&](int from,int to){
            auto e=event(160,183.f+40*from);
            auto end=e.withNewPosition(event(160,183.f+40*to).position);
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        rack.set({});view.setSize(width,height);
        for(bool russian:{false,true}){
            rift::uiChoice().store(russian);
            const auto tag=juce::String(width)+(russian?"-ru":"-en");
            view.openSection(false);
            CHECK(view.isVisible()&&!button("Remove")&&!button("Duplicate"));
            if(width==990)CHECK(save("empty"+tag));
            view.openCatalog(true);
            CHECK(save("catalog-"+tag));
            for(auto& guide:rift::pedalGuide::entries){
                CHECK(guide.description.text().isNotEmpty()&&guide.tip.text().isNotEmpty());
                const auto& model=rift::pedalGuide::model(guide);
                const auto initial=rift::pedalGuide::starter(guide);
                const int controls=guide.chain()?rift::pedalGuide::pathModel(guide.block).controls:4;
                for(int n=0;n<controls;++n){
                    auto& dial=model.controls[n];
                    CHECK(initial[n]>=dial.lo&&initial[n]<=dial.hi);
                    CHECK(guide.notes[n].text().isNotEmpty());
                }
                auto name=guide.chain()?"path"+juce::String(guide.block):"model"+juce::String(guide.type);
                CHECK(button(name));CHECK(rack.board().count==0);
                if(guide.chain()){
                    applied=modified=-1;
                    CHECK(button("Starter")&&applied==guide.block&&settings[applied]==rift::pedalGuide::starter(guide));
                    const int n=rift::pedalGuide::pathModel(guide.block).controls;
                    auto* knob=dynamic_cast<juce::Slider*>(view.findChildWithID("dial"+juce::String(n-1)));
                    CHECK(knob&&knob->isVisible());
                    knob->setValue(knob->getMinimum(),juce::sendNotificationSync);
                    CHECK(modified==applied&&settings[applied][n-1]==float(knob->getMinimum()));
                    const bool previous=enabled[applied];
                    CHECK(button("On")&&enabled[applied]!=previous);
                    CHECK(!button("Add"));
                }
                CHECK(button("Guide"));
                if(guide.block==10||guide.type==P::PingPong)CHECK(save("guide-"+name+"-"+tag));
                CHECK(button("Catalog"));
            }
            view.openEffect(10);
            CHECK(button("variant1")&&rack.board().count==0);
            CHECK(save("delay-"+tag));
            CHECK(label("Add").containsIgnoreCase(rift::uiText("Output","выход"))&&!button("Replace"));
            CHECK(button("Starter")&&button("Add"));
            view.openSection(false);
            CHECK(!button("Remove")&&!button("Duplicate"));
            view.openSection(true);
            auto one=rack.board();
            CHECK(one.count==1&&one.split==0&&one.slots[0].type==P::PingPong&&one.slots[0].value==P::starter(P::PingPong).value);
            CHECK(button("Guide")&&button("variant0")&&!button("Add"));
            CHECK(button("variant1")&&!button("Add")&&!button("PRE")&&!button("POST"));
            CHECK(label("variant0")==rift::uiText("Ping Pong · Output","Ping Pong · Выход"));
            if(width==990)CHECK(save("replace-"+tag));
            CHECK(button("Replace"));
            CHECK(rack.board().count==1&&rack.board().slots[0].type==P::Digital);
            CHECK(button("Undo")&&rack.board().slots[0].type==P::PingPong);
            CHECK(button("Redo")&&rack.board().slots[0].type==P::Digital);
            CHECK(button("Remove"));
            CHECK(button("Undo")&&rack.board().count==1&&button("Redo")&&!rack.board().count);
            // Browsing is silent, including when Classic is already enabled.
            enabled[10]=true;
            view.openCatalog(false);
            CHECK(button("POST")&&button("model13")&&enabled[10]&&!rack.board().count);
            CHECK(label("DisableClassic").isNotEmpty());
            CHECK(!view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&enabled[10]);
            if(width==990)CHECK(save("stack-"+tag));
            CHECK(button("DisableClassic")&&!enabled[10]&&!rack.board().count);
            CHECK(label("DisableClassic").isEmpty());
            CHECK(button("Add")&&rack.board().count==1&&rack.board().split==0&&rack.board().slots[0].enabled);
            CHECK(button("PRE")&&button("model14")&&label("Add").isNotEmpty());
            CHECK(label("Add").containsIgnoreCase(rift::uiText("Input","вход")));
            CHECK(escape()&&label("model13").isNotEmpty()&&escape()&&label("Remove").isNotEmpty());
            CHECK(button("On")&&!rack.board().slots[0].enabled&&button("On"));
            CHECK(escape()&&!view.isVisible());
            view.openSection(true);
            CHECK(button("Remove")&&!rack.board().count);
            // PRE/POST can be changed without publishing. Guide values are
            // applied to the draft before Add commits the chosen settings.
            view.openCatalog(false);
            CHECK(button("model22")&&label("Add").containsIgnoreCase(rift::uiText("Input","вход"))&&button("POST"));
            CHECK(button("Guide")&&!button("Add")&&button("Starter")&&!rack.board().count);
            CHECK(label("Add").containsIgnoreCase(rift::uiText("Output","выход"))&&button("Add"));
            CHECK(rack.board().slots[0].type==P::Flanger&&!rack.board().split&&rack.board().slots[0].enabled);
            CHECK(button("Undo")&&!rack.board().count&&button("Redo")&&rack.board().count==1);
            CHECK(button("Undo")&&!rack.board().count);
            CHECK(button("Catalog")&&button("model22")&&button("PRE")&&button("Add"));
            CHECK(rack.board().split==1&&!button("Redo"));
            // An external patch invalidates the old undo stack and selection.
            CHECK(rack.set({})&&button("Undo")&&!rack.board().count&&!button("Redo")&&!button("Undo"));
            view.openEffect(12);
            CHECK(button("Add")&&rack.board().slots[0].type==P::Compressor&&rack.board().split==1);
            CHECK(button("Remove"));
            view.canBypass=[](int block){return block!=0&&block!=1;};
            view.openEffect(0);
            CHECK(button("Starter")&&applied==0&&settings[0][0]==-60&&!button("On"));
            bool gateActive=enabled[0];
            CHECK(!view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&enabled[0]==gateActive);
            view.openEffect(1);
            CHECK(button("Starter")&&applied==1&&settings[1][0]==-2&&!button("On"));
            if(width==720)CHECK(save("fixed-"+tag));
            view.canBypass={};
            view.openEffect(6);CHECK(button("model0")&&!button("Replace"));
            CHECK(button("Close")&&rack.board().count==0);
        }
        rift::uiChoice().store(false);
        view.open();if(width==990)CHECK(save("empty"));
        CHECK(add(P::Gate)&&add(P::Moss)&&add(P::Razor)&&add(P::Harmony));
        CHECK(add(P::Tape,true)&&add(P::Shimmer,true)&&add(P::Limiter,true));
        auto b=rack.board();CHECK(b.count==7&&b.split==4&&b.slots[5].type==P::Shimmer);
        view.openSection(true);
        // Returning to POST keeps the last added pedal selected.
        CHECK(button("On")&&!rack.board().slots[6].enabled&&button("On"));
        select(1);CHECK(save(juce::String(width)));
        if(width==990){
            select(6);CHECK(save("halo"));select(5);CHECK(save("spool"));select(1);
        }
        click(454,499);CHECK(!rack.board().slots[1].enabled);
        click(252,223);CHECK(rack.board().slots[1].enabled);
        CHECK(button("Duplicate")&&rack.board().slots[2].type==P::Moss);
        auto* dial=dynamic_cast<juce::Slider*>(view.findChildWithID("dial0"));CHECK(dial);
        dial->onDragStart();
        dial->setValue(55,juce::sendNotificationSync);
        dial->setValue(73,juce::sendNotificationSync);
        dial->onDragEnd();
        b=rack.board();CHECK(b.slots[2].value[0]==73&&b.slots[1].value[0]==23);
        CHECK(button("Undo")&&rack.board().slots[2].value[0]==23);
        CHECK(button("Redo")&&rack.board().slots[2].value[0]==73);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::upKey))&&rack.board().slots[2].value[0]==73);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::downKey))&&rack.board().slots[2].value[0]==73);
        CHECK(button("Earlier")&&rack.board().slots[1].value[0]==73);
        CHECK(button("Later")&&button("Move to POST")&&rack.board().slots[7].value[0]==73);
        CHECK(button("Remove")&&rack.board().count==7);
        move(0,7);b=rack.board();CHECK(b.split==3&&b.slots[6].type==P::Gate);
        CHECK(button("Undo")&&rack.board().split==4&&rack.board().slots[0].type==P::Gate);
        CHECK(button("Redo")&&rack.board().split==3&&rack.board().slots[6].type==P::Gate);
        move(7,0);b=rack.board();CHECK(b.split==4&&b.slots[0].type==P::Gate);
        move(0,4);b=rack.board();CHECK(b.split==3&&b.slots[3].type==P::Gate);
        move(4,3);b=rack.board();CHECK(b.split==4&&b.slots[3].type==P::Gate);
        CHECK(!view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))&&rack.board().slots[3].enabled);
        for(int i=0;i<5;++i)CHECK(add(P::Tape));
        CHECK(rack.board().count==12&&!button("Duplicate")&&!button("PRE"));
        const auto full=rack.board();
        CHECK(button("Guide")&&button("variant0")&&button("Replace"));
        CHECK(rack.board().count==12&&rack.board().split==full.split);
        CHECK(rack.board().slots[full.split-1].id==full.slots[full.split-1].id&&
              rack.board().slots[full.split-1].type==P::PingPong);
        CHECK(button("Undo")&&rack.board().slots[full.split-1].type==P::Tape);
        CHECK(button("Catalog")&&button("model0")&&!button("Add")&&button("Board"));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
        view.open();CHECK(button("Close")&&!view.isVisible());
        if(width==990){
            rack.set({});view.open();
            for(int i=0;i<P::types;++i){
                CHECK(add(P::Type(i)));CHECK(rack.board().slots[0].type==i);
                CHECK(save("model-"+juce::String(i)));
                CHECK(button("Starter")&&rack.board().slots[0].value==P::starter(P::Type(i)).value);
                CHECK(button("Remove"));
            }
            view.setVisible(false);
        }
    }
    rift::uiChoice().store(originalLanguage);
    juce::MemoryBlock bytes;
    juce::MemoryOutputStream out(bytes,false);
    rift::PedalBoard session;
    CHECK(session.add(P::Compressor,false)&&session.add(P::Tape,true));
    session.slots[0].adjust(1,2.4f);
    CHECK(rack.set(session));rack.write(out);out.flush();CHECK(bytes.getSize()==348);
    juce::MemoryInputStream input(bytes,false);
    rift::PedalRack restored;CHECK(restored.restore(&input)&&input.getNumBytesRemaining()==0);
    CHECK(restored.board().slots[0].value[1]==2.4f&&restored.board().split==1);
    CHECK(changes>70);std::cout<<"Pedal catalog, routing, history, shortcuts, state, limits and renders passed\n";
}
