#include "../Source/Rift.cpp"
#include "../Source/GraphView.h"
#include <iostream>

#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)

int main(){
    using namespace rift;
    juce::ScopedJuceInitialiser_GUI gui;
    auto owner=std::make_unique<Processor>();
    auto& p=*owner;
    p.prepareToPlay(48000,512);
    GraphView view(p);
    int external=-1;
    view.editExternal=[&](int page){external=page;};
    int returns=0;
    view.dismissed=[&]{if(!view.isVisible())++returns;};
    const auto laneB=[&]{return p.parallel.settings();};
    auto click=[&](const char* id){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(id));
        if(!b||!b->isVisible()||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto set=[&](const char* id,double value){
        auto* s=dynamic_cast<juce::Slider*>(view.findChildWithID(id));
        if(!s||!s->isVisible()||!s->isEnabled())return false;
        s->setValue(value,juce::sendNotificationSync);return true;
    };
    auto choose=[&](const char* id,int n){
        auto* c=dynamic_cast<juce::ComboBox*>(view.findChildWithID(id));
        if(!c||!c->isVisible()||!c->isEnabled())return false;
        c->setSelectedId(n,juce::sendNotificationSync);return true;
    };
    auto save=[&](juce::String name){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/graph-"+name+".png"));
        stream.setPosition(0);stream.truncate();
        return juce::PNGImageFormat().writeImageToStream(image,stream);
    };
    auto render=[&]{
        juce::AudioBuffer<float> data(2,512);
        for(int i=0;i<512;i++){
            data.setSample(0,i,.12f*std::sin(.042f*i));
            data.setSample(1,i,.15f*std::sin(.054f*i));
        }
        p.processGuitar(data);
        return data.getMagnitude(0,512);
    };
    using Point=juce::Point<float>;
    for(int w:{720,990,1536}){
        view.applyTheme(Theme::get(0));
        p.applyPreset(0,false);p.changeRoute({});
        CHECK(p.parallel.configure(ParallelState{}));
        int h=w==720?559:w==990?768:1192;
        view.setSize(w,h);view.open();
        const float scale=std::min((w-16.f)/960,(h-14.f)/730);
        auto at=[&](float x,float y){return Point(w*.5f+(x-480)*scale,h*.5f+(y-365)*scale);};
        auto strip=[&](int lane,bool active=true){
            auto s=laneB();
            if(!lane){s.route=p.route().advanced?p.route():Route{};for(int i=0;i<rift::count;i++)s.values[i]=p.read(i);}
            return GraphBlocks::Strip(s,active);
        };
        auto spot=[&](int lane,float index){
            return at(64+832*index/std::max(1,strip(lane).count),p.route().advanced&&laneB().on?205+146*lane:270);
        };
        auto node=[&](int lane,int id){return spot(lane,strip(lane).index(id)+.5f);};
        auto spare=[&](int lane,int id){
            auto bank=strip(lane,false);
            return at(148+796*(bank.index(id)+.5f)/std::max(1,bank.count),450);
        };
        auto event=[&](Point pt,int clicks=1){
            auto t=juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pt,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,pt,t,clicks,false);
        };
        auto tap=[&](Point pt,int clicks=1){auto e=event(pt,clicks);view.mouseDown(e);view.mouseUp(e);};
        auto drag=[&](Point a,Point b){
            auto e=event(a),end=e.withNewPosition(b);
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        CHECK(view.isVisible()&&!p.route().advanced&&!laneB().on);
        // Opening, choosing, inspecting or dropping at the same location
        // leaves the standard route alone. Parameter controls are live.
        int opened=-1;
        view.editBlock=[&](int,int id){opened=id;};
        view.open();tap(node(0,6));
        CHECK(opened==-1&&click("edit")&&opened==6);
        tap(node(0,7),2);CHECK(opened==7);
        returns=0;opened=-1;
        view.setVisible(false);view.open();
        CHECK(!returns&&click("edit")&&opened==7&&!p.route().advanced);
        CHECK(click("done")&&returns==1&&!view.isVisible());
        view.open();opened=-1;
        CHECK(click("edit")&&opened==7);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&returns==2&&!view.isVisible());
        view.open();
        tap(node(0,6));CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::returnKey))&&opened==6);
        CHECK(!click("undo")&&!p.route().advanced&&click("standard")&&!click("undo"));
        CHECK(set("A-gain",7.5)&&std::abs(p.read(gain)-7.5)<.001f&&!p.route().advanced);
        CHECK(click("undo")&&choose("head",2)&&!p.route().advanced&&click("undo"));
        drag(node(0,0),spot(0,1));
        CHECK(!p.route().advanced&&!click("undo"));
        const auto initial=p.route().pack();
        tap(node(0,6));if(w==990)CHECK(save("standard"));
        // The first actual routing change is one undo step, including
        // switching to custom. An in-place undo restores standard mode.
        drag(node(0,0),spot(0,5));
        CHECK(p.route().advanced&&strip(0).index(0)==4);
        CHECK(click("undo")&&p.route().pack()==initial);
        CHECK(click("redo")&&p.route().advanced&&click("undo")&&p.route().pack()==initial);
        tap(node(0,6));
        CHECK(click("earlier")&&p.route().advanced&&click("undo")&&p.route().pack()==initial);
        CHECK(click("bypass")&&p.route().advanced&&!p.enabledBlock(6));
        CHECK(click("undo")&&p.route().pack()==initial&&p.enabledBlock(6));
        CHECK(click("spares"));tap(spare(0,10));CHECK(p.route().advanced&&p.enabledBlock(10));
        CHECK(click("undo")&&!p.enabledBlock(10)&&p.route().pack()==initial);
        CHECK(render()>0&&p.parallel.takePeak(0)>0&&p.parallel.takePeak(1)==0);
        const auto jack=at(32,260);
        drag(jack,at(120,340));
        CHECK(!p.route().advanced&&!laneB().on);
        CHECK(click("split")&&p.route().advanced&&laneB().on&&click("undo"));
        CHECK(p.route().pack()==initial&&!laneB().on);
        CHECK(click("advanced")&&p.route().advanced&&!laneB().on);
        tap(jack);CHECK(!laneB().on);
        drag(jack,at(120,340));
        CHECK(p.route().advanced&&!laneB().on&&!click("mixer")&&!click("soloB"));
        CHECK(click("split")&&laneB().on&&click("mixer"));
        CHECK(render()>0&&p.parallel.takePeak(0)>0&&p.parallel.takePeak(1)>0);
        CHECK(click("undo")&&!laneB().on&&p.route().advanced);
        CHECK(click("redo")&&laneB().on&&p.route().advanced);
        tap(jack);CHECK(laneB().on&&click("split")&&!laneB().on&&p.route().advanced);
        auto* reset=dynamic_cast<juce::TextButton*>(view.findChildWithID("reset"));
        CHECK(reset&&!reset->getButtonText().endsWith(" A"));
        view.editBlock=[](int,int){};view.open();tap(node(0,6));
        if(w==990)CHECK(save("single"));
        CHECK(click("split")&&laneB().on);
        if(w==990)CHECK(save("mixer"));
        view.editBlock={};
        CHECK(set("A-pan",-30)&&set("B-pan",45)&&set("blend",36));
        CHECK(laneB().panA==-30&&laneB().panB==45&&laneB().blend==36);
        CHECK(click("split")&&!laneB().on&&!click("mixer")&&!click("soloA")&&!click("soloB"));
        CHECK(click("split")&&laneB().on&&laneB().blend==36&&laneB().panA==-30&&laneB().panB==45);
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&view.isVisible()&&!set("blend",22));
        CHECK(click("mixer"));
        CHECK(set("A-output",-8)&&set("B-output",-4));
        CHECK(std::abs(p.read(output)+8)<.001f&&std::abs(laneB().values[output]+4)<.001f);
        CHECK(click("soloA")&&laneB().solo==1&&!set("blend",5));
        CHECK(click("soloB")&&laneB().solo==2&&click("soloB")&&laneB().solo==0);
        CHECK(click("invert")&&laneB().invert&&click("invert"));
        tap(node(0,6));
        CHECK(choose("head",2)&&choose("channel",2));
        CHECK(p.ampModel->getIndex()==1&&p.read(channel)==1&&laneB().head==3);
        CHECK(!set("A-tightness",9)&&set("A-gain",7.5));
        CHECK(std::abs(p.read(gain)-7.5)<.001f);
        auto* knob=dynamic_cast<juce::Slider*>(view.findChildWithID("A-gain"));
        CHECK(knob);
        knob->onDragStart();
        CHECK(set("A-gain",5.5)&&set("A-gain",3.1)&&set("A-gain",2));
        knob->onDragEnd();
        CHECK(click("undo")&&std::abs(p.read(gain)-7.5)<.001f);
        tap(node(1,6));
        CHECK(set("B-tightness",8)&&set("B-impact",5.5));
        CHECK(std::abs(laneB().values[tightness]-8)<.001f&&std::abs(p.read(tightness)-factory::tone(0)[tightness])<.001f);
        CHECK(click("undo")&&laneB().values[impact]==factory::tone(7)[impact]);
        CHECK(click("redo")&&laneB().values[impact]==5.5f);
        drag(node(1,8),spot(1,2));
        CHECK(strip(1).index(8)==2&&p.route().order==Route::standard);
        tap(node(1,7));
        CHECK(render()>0);
        juce::Thread::sleep(60);
        juce::Timer::callPendingTimersSynchronously();
        view.editBlock=[](int,int){};view.open();
        for(int i=0;i<Theme::count;i++){
            view.applyTheme(Theme::get(i));
            CHECK(save(juce::String(w)+"-"+juce::String(i)));
        }
        view.editBlock={};view.open();
        CHECK(click("reset")&&laneB().route.order==Route::standard);
        tap(node(0,7));
        CHECK(choose("cabinet",3)&&p.read(cabType)==2&&laneB().values[cabType]==factory::tone(7)[cabType]);
        drag(node(0,6),spot(1,2));
        CHECK(laneB().head==1&&laneB().values[channel]==1&&strip(1).index(6)==2);
        CHECK(std::abs(laneB().values[gain]-7.5)<.001f&&p.route().order==Route::standard);
        CHECK(click("undo")&&laneB().head==3&&laneB().route.order==Route::standard);
        tap(node(1,6));CHECK(!laneB().active(10));
        tap(spare(1,10));CHECK(laneB().active(10)&&set("B-timeMs",410));
        const auto prevB=laneB().route.order;
        drag(node(1,10),spot(0,3));
        CHECK(strip(0).index(10)==3&&p.enabledBlock(10)&&p.read(timeMs)==410);
        CHECK(laneB().route.order==prevB&&laneB().active(10));
        CHECK(click("earlier")&&strip(0).index(10)==2);
        CHECK(click("later")&&strip(0).index(10)==3);
        CHECK(click("reset")&&p.route().order==Route::standard);
        // Replacing an active instance never creates a duplicate.
        CHECK(set("A-timeMs",500));drag(node(0,10),spot(1,1));
        CHECK(strip(1).index(10)==1&&laneB().values[timeMs]==500);
        CHECK(click("undo")&&laneB().values[timeMs]==410);
        drag(node(0,10),at(420,445));CHECK(!p.enabledBlock(10));
        drag(spare(0,10),spot(0,1));
        CHECK(strip(0).index(10)==1&&p.read(timeMs)==500);
        CHECK(click("undo")&&!p.enabledBlock(10));
        CHECK(click("redo")&&p.enabledBlock(10));
        for(int l=0;l<2;l++){
            tap(at(87,135+146*l));
            for(int i=0;i<12;i++){
                if(strip(l).index(i)<0)tap(spare(l,i));
                CHECK(strip(l).index(i)>=0);
                tap(node(l,i));CHECK(click("bypass")&&strip(l).index(i)<0);
                CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey)));
                CHECK(strip(l).index(i)>=0);
            }
            if((l?laneB().route:p.route()).order!=Route::standard)CHECK(click("reset"));
        }
        CHECK(strip(0).count==12&&strip(1).count==12);
        // Emptying and rebuilding a path keeps its parameters and order valid.
        for(int id=0;id<12;id++)drag(node(1,id),at(420,445));
        CHECK(strip(1).count==0);
        drag(spare(1,10),spot(1,0));
        CHECK(strip(1).count==1&&laneB().values[timeMs]==410);
        CHECK(click("undo")&&strip(1).count==0);
        for(int id=0;id<12;id++)CHECK(click("undo"));
        CHECK(strip(1).count==12&&laneB().route.order==Route::standard);
        if(w==990)CHECK(save("all"));
        drag(node(0,1),spot(0,12));CHECK(p.route().order[11]==1);
        CHECK(!click("later"));
        drag(node(1,0),spot(1,12));CHECK(laneB().route.order[11]==0);
        // A dormant custom setup must not leak its B lane, order or amp
        // bypass into the standard display. Preserve it until reselected.
        tap(node(0,6));CHECK(click("bypass")&&!p.enabledBlock(6));
        CHECK(click("standard")&&!p.route().advanced&&view.isVisible()&&p.enabledBlock(6));
        const auto stored=p.route().pack();
        CHECK(!click("split")&&!click("mixer")&&!click("earlier"));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&view.isVisible()); // close drag shelf
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
        view.open();tap(node(0,6));
        CHECK(set("A-gain",4.4)&&std::abs(p.read(gain)-4.4)<.001f&&p.route().pack()==stored);
        CHECK(click("undo")&&p.route().pack()==stored&&!click("bypass"));
        drag(node(0,0),spot(0,4));CHECK(p.route().pack()==stored);
        tap(node(0,10));CHECK(click("bypass")&&!p.enabledBlock(10)&&p.route().pack()==stored);
        CHECK(click("catalog")&&click("spares"));tap(spare(0,10));CHECK(p.enabledBlock(10)&&p.route().pack()==stored);
        if(w==990){
            view.editBlock=[](int,int){};view.open();CHECK(save("saved"));
            view.editBlock={};view.open();
        }
        CHECK(laneB().on&&click("advanced")&&p.route().advanced&&laneB().on);
        CHECK(p.route().order[11]==1&&laneB().route.order[11]==0);
        CHECK(!p.enabledBlock(6)&&click("undo")&&p.route().pack()==stored&&p.enabledBlock(6));
        CHECK(click("redo")&&!p.enabledBlock(6));
        tap(spare(0,6));CHECK(p.enabledBlock(6));
        drag(node(0,1),spot(0,12));CHECK(p.route().order[11]==1);
        juce::MemoryBlock bytes;
        p.getStateInformation(bytes);p.parallel.configure(ParallelState{});
        p.changeRoute({});p.setStateInformation(bytes.getData(),int(bytes.getSize()));
        CHECK(p.route().order[11]==1&&laneB().route.order[11]==0&&laneB().on);
        CHECK(laneB().panA==-30&&laneB().values[timeMs]==410&&laneB().blend==36);
        auto e=event(node(1,10));auto end=e.withNewPosition(spot(0,0));
        view.mouseDown(e);view.mouseDrag(end);
        if(w==990)CHECK(save("drag"));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&view.isVisible());
        view.mouseUp(end);CHECK(p.route().order[11]==1);
        view.mouseDown(e);view.mouseDrag(end);
        p.changeRoute({Route::standard,0,true});
        view.mouseUp(end);CHECK(p.route().order==Route::standard&&!click("undo"));
        tap(node(0,6));CHECK(click("external")&&external==0&&view.isVisible());
        view.open();tap(node(0,7));CHECK(click("external")&&external==1&&view.isVisible());
        view.open();tap(node(0,8));CHECK(click("external")&&external==3&&view.isVisible());
        // An external router in A cannot be overwritten by a cross-lane drop.
        const char* model=R"({"version":"0.5.4","architecture":"Linear","sample_rate":44100,"config":{"receptive_field":1,"bias":false},"weights":[0.85]})";
        RigSetup setup;setup.nam=true;setup.dual=true;setup.a=4;setup.b=6;
        setup.files[2].bytes.append(model,std::strlen(model));
        CHECK(p.configureRig(setup));
        view.open();tap(node(0,6));
        CHECK(!choose("head",2)&&!set("A-gain",5));
        drag(node(0,6),spot(1,0));CHECK(laneB().route.order[0]==1);
        drag(node(1,6),spot(0,0));CHECK(p.route().order==Route::standard);
        tap(node(0,7));CHECK(!choose("cabinet",1));
        if(w==990)CHECK(save("dual-cab"));
        CHECK(p.configureRig({}));
        int openLane=-1,openId=-1;
        view.editBlock=[&](int l,int id){openLane=l;openId=id;};
        view.open();tap(node(1,6));tap(node(1,6),2);CHECK(view.isVisible()&&openId==-1&&!click("edit"));
        for(int id=0;id<12;id++){
            openId=-1;
            view.open();tap(node(0,id));CHECK(view.isVisible()&&openId==-1);
            if(id%2)tap(node(0,id),2);else CHECK(click("edit"));
            CHECK(view.isVisible()&&openLane==0&&openId==id);
        }
        CHECK(click("catalog")); // back from the drag shelf
        for(int id=12;id<=15;id++){
            view.open();CHECK(click(id==12?"pre":id==13?"post":id==14?"master":"catalog"));
            CHECK(view.isVisible()&&openLane==0&&openId==id);
        }
        const auto oldLanguage=uiChoice().exchange(true);
        view.open();if(w==990)CHECK(save("ru"));
        uiChoice().store(oldLanguage);view.editBlock={};
        view.open();CHECK(click("done")&&!view.isVisible());
        p.parallel.takePeak(0);p.parallel.takePeak(1);
        CHECK(render()>0&&p.parallel.takePeak(0)==0&&p.parallel.takePeak(1)==0);
    }
    // Monitoring cannot change either channel, even in a legacy project
    // with dormant settings for a second path and an amp bypass.
    for(bool custom:{false,true})for(bool split:{false,true}){
        Route route;
        route.advanced=custom;
        if(!custom){route.move(0,5);route.skipped=1<<Route::Amplifier;}
        p.changeRoute(route);
        auto b=laneB();b.on=split;CHECK(p.parallel.configure(b));
        auto capture=[&](bool visible){
            p.prepareToPlay(48000,512);
            if(visible)view.open();else view.setVisible(false);
            juce::AudioBuffer<float> data(2,512);
            for(int i=0;i<512;i++){
                data.setSample(0,i,.09f*std::sin(.025f*i));
                data.setSample(1,i,.11f*std::sin(.081f*i));
            }
            p.processGuitar(data);return data;
        };
        auto closed=capture(false),opened=capture(true);
        CHECK(p.route().pack()==route.pack()&&laneB().on==split);
        for(int c=0;c<2;c++)for(int i=0;i<512;i++)CHECK(closed.getSample(c,i)==opened.getSample(c,i));
    }
    // The host owns Space for transport. The standalone shortcut exercised
    // above must not remove a block from a VST3 or AU project.
    for(auto type:{Processor::wrapperType_VST3,Processor::wrapperType_AudioUnit}){
        Processor::setTypeOfNextNewPlugin(type);
        auto plugin=std::make_unique<Processor>();
        Processor::setTypeOfNextNewPlugin(Processor::wrapperType_Undefined);
        GraphView hosted(*plugin);hosted.open();
        CHECK(plugin->wrapperType==type);
        const auto before=plugin->route().pack();
        CHECK(!hosted.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey)));
        CHECK(plugin->route().pack()==before&&plugin->enabledBlock(Route::Amplifier));
    }
    std::cout<<"Graph: gestures, controls, dual routing, state, meters, bank, navigation and renders OK\n";
}
