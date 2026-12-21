#define RIFT_TEMP_PREFERENCES 1
#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Integration failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    CHECK(languageFile().replaceWithText("en")&&!uiRussian());
    auto first=std::make_unique<Processor>(),second=std::make_unique<Processor>();
    auto& p=*first;auto& q=*second;
    CHECK(!p.legacyTone()&&p.currentHead()==int(Head::Strike));
    p.prepareToPlay(48000,64);
    auto r=p.route();r.advanced=true;p.changeRoute(r);
    auto eq=p.masterEq.snapshot();eq.enabled=true;eq.bands[0].gain=-5;
    eq.curves[2].size=2;eq.curves[2].points={{{.18f,-4},{.6f,3}}};
    CHECK(p.masterEq.set(eq));
    p.powerStage.studio.values[StudioParameters::Iron]->setValueNotifyingHost(.42f);
    CHECK(p.saveScene(1,"Lead"));
    p.applyPreset(7,false);CHECK(p.saveScene(3,"Rhythm"));
    auto data=p.patch("Live");
    CHECK(JSON::toString(data).getNumBytesAsUTF8()<65536);
    CHECK(q.recall(JSON::parse(JSON::toString(data)))&&q.recallScene(1));
    CHECK(q.masterEq.snapshot().bands[0].gain==-5&&q.powerStage.snapshot().studio.iron==42);
    auto corrupt=data.clone();corrupt.getDynamicObject()->setProperty("masterEq","316.corrupt");
    CHECK(!q.recall(corrupt)&&q.powerStage.snapshot().studio.iron==42);
    MemoryBlock state;p.getStateInformation(state);q.setStateInformation(state.getData(),int(state.getSize()));
    CHECK(q.masterEq.snapshot().enabled&&q.hasScene(1)&&q.hasScene(3)&&!q.hasScene(0)&&q.recallScene(1));
    CHECK(q.powerStage.snapshot().studio.iron==42);
    CHECK(q.masterEq.snapshot().curves[2].points[0].db==-4);
    auto old=p.patch("Legacy",false);old.getDynamicObject()->removeProperty("masterEq");
    for(auto* par:p.powerStage.studio.values)old["values"].getDynamicObject()->removeProperty(par->getParameterID());
    old.getDynamicObject()->setProperty("program",25);
    CHECK(q.recall(old)&&q.legacyTone()&&!q.modernLead.load());
    CHECK(q.recall(data)&&!q.legacyTone());
    CHECK(q.recall(old)&&!q.masterEq.snapshot().enabled&&q.powerStage.snapshot().studio.iron==0);
    std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
    auto& view=*editor;view.setVisible(true);
    auto press=[](Component& parent,String id){
        auto* b=dynamic_cast<Button*>(parent.findChildWithID(id));
        if(!b||!b->isVisible()||!b->isEnabled()||!b->onClick||!parent.getLocalBounds().contains(b->getBounds())){
            std::cerr<<"Unavailable control "<<id<<std::endl;return false;
        }
        b->onClick();return true;
    };
    auto click=[&](String id){return press(view,id);};
    auto shot=[&](String name){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/ui-"+name+".png"));
        out.setPosition(0);out.truncate();return PNGImageFormat().writeImageToStream(image,out);
    };
    auto* eqPage=view.findChildWithID("masterEq");
    auto* cab=view.findChildWithID("powerView");
    auto* rig=view.findChildWithID("rigView");
    auto* graph=dynamic_cast<FlowView*>(view.findChildWithID("graphView"));
    CHECK(cab&&eqPage&&graph&&rig);
    CHECK(!view.findChildWithID("Tools")&&!view.findChildWithID("chain"));
    CHECK(!view.findChildWithID("A / B")&&!view.findChildWithID("Compare"));
    auto* undo=view.findChildWithID("Undo");auto* redo=view.findChildWithID("Redo");
    CHECK(undo&&redo&&!undo->isEnabled()&&!redo->isEnabled());
    auto legacyMode=[&](bool enabled){auto route=p.route();route.advanced=enabled;p.changeRoute(route);};
    auto standard=[&]{legacyMode(false);return click("Full chain")&&press(*graph,"done")&&!p.matrix.active();};
    CHECK(standard()&&!p.parallel.enabled());
    // An edited legacy rack is visible and switchable on the main FX page.
    PedalBoard wet;
    CHECK(wet.add(Pedal::Digital,true)&&wet.add(Pedal::Flanger,true)&&p.pedals.set(wet));
    auto* extra=view.findChildWithID("chainExtras");
    CHECK(extra&&click("section4")&&extra->isVisible());
    CHECK(press(*extra,"power0")&&!p.pedals.board().slots[0].enabled&&!p.matrix.active());
    CHECK(press(*extra,"power0")&&p.pedals.board().slots[0].enabled);
    auto f=p.flowSnapshot();
    CHECK(f.addPedal(f.count,Pedal::make(Pedal::Ducking))&&f.addBlock(f.count,Route::Delay)&&f.duplicate(f.count-1));
    CHECK(f.addPedal(f.count,Pedal::make(Pedal::PingPong))&&p.applyFlow(f));
    for(int style=0;style<3;style++){
        static_cast<Panel&>(view).setStyle(style);
        view.setSize(720,559);
        CHECK(click("section4")&&shot("extra-"+String(style))&&extra->isVisible());
        CHECK(press(*extra,"next")&&press(*extra,"power0"));
        auto applied=p.matrix.snapshot();
        CHECK(applied.nodes[f.count-1].enabled==(style==1));
        CHECK(press(*extra,"previous")&&press(*extra,"name1")&&graph->isVisible());
        CHECK(press(*graph,"bypass")&&press(*graph,"done"));
        CHECK(p.matrix.snapshot().nodes[f.find(FlowNode::PedalFX,1)].enabled==(style==1));
    }
    static_cast<Panel&>(view).setStyle(0);
    p.applyPreset(0,true);
    CHECK(click("section0")&&!extra->isVisible()&&click("section1"));
    CHECK(!view.findChildWithID("Simple")&&!view.findChildWithID("Advanced"));
    CHECK(click("Power")&&p.read(power)==0);
    CHECK(shot("bypass")&&click("Restore power")&&p.read(power)==1);
    CHECK(!view.findChildWithID("Restore power")->isVisible());
    const bool originalLanguage=uiRussian();
    p.setCurrentProgram(0);
    CHECK(click("section1")&&shot("strike"));
    for(auto id:{"Classic","Modern Lead","Strike"})CHECK(!view.findChildWithID(id));
    CHECK(click("Amp / NAM")&&!rig->findChildWithID("Razor Lead + Strike"));
    p.applyPreset(3,false);
    const auto cleanGain=p.read(gain);
    for(int id:catalogue)CHECK(press(*rig,"head"+String(id))&&p.currentHead()==id);
    CHECK(!rig->findChildWithID("head4")&&!rig->findChildWithID("head5"));
    CHECK(p.currentHead()==int(Head::Strike)&&p.read(channel)==2);
    CHECK(p.read(gain)==cleanGain&&p.getCurrentProgram()==3&&shot("strike-selector"));
    CHECK(press(*rig,"head6")&&p.currentHead()==int(Head::Strike));
    rig->setVisible(false);
    CHECK(q.recall(p.patch("Strike test"))&&q.currentHead()==int(Head::Strike));
    CHECK(p.saveScene(0,"Strike"));
    MemoryBlock saved;p.getStateInformation(saved);
    q.setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(q.currentHead()==int(Head::Strike)&&!q.legacyTone());
    q.applyStoredProgram(34,false);q.razorStrike=true;
    auto oldStrike=q.patch("Legacy strike");
    CHECK(q.recall(oldStrike)&&q.currentHead()==int(Head::Razor)&&q.razorStrike.load());
    MemoryBlock legacy;q.getStateInformation(legacy);
    q.setStateInformation(legacy.getData(),int(legacy.getSize())-1);
    CHECK(!q.razorStrike.load()&&q.modernLead.load());
    CHECK(q.recallScene(0)&&q.currentHead()==int(Head::Strike));
    view.setSize(720,559);
    legacyMode(true);CHECK(click("Full chain")&&press(*graph,"done"));
    CHECK(click("section1")&&shot("strike-advanced"));
    *p.ampModel=0;
    CHECK(view.createComponentSnapshot(view.getLocalBounds()).isValid()&&p.read(channel)==0);
    *p.ampModel=4;
    CHECK(view.createComponentSnapshot(view.getLocalBounds()).isValid()&&p.read(channel)==2);
    CHECK(standard());
    p.setCurrentProgram(0);
    for(int width:{720,990,1536}){
        view.setSize(width,roundToInt(width*1192./1536.));
        for(int style=0;style<3;++style){
            static_cast<Panel&>(view).setStyle(style);
            CHECK(click("section1")&&shot("amp-"+String(width)+"-"+String(style)));
            CHECK(!undo->getBounds().intersects(redo->getBounds()));
            CHECK(!redo->getBounds().intersects(view.findChildWithID("cal")->getBounds()));
            CHECK(click("Amp / NAM")&&rig->isVisible()&&press(*rig,"browseTones"));
            auto* online=rig->findChildWithID("toneView");
            CHECK(online&&online->isVisible()&&press(*online,"Done")&&rig->isVisible());
            CHECK(press(*rig,"myNAM"));
            auto* shelf=rig->findChildWithID("namLibrary");
            CHECK(shelf&&shelf->isVisible()&&press(*shelf,"closeLibrary")&&rig->isVisible());
            CHECK(press(*rig,"closeRig"));
            CHECK(click("section3")&&eqPage->isVisible());
            CHECK(eqPage->getY()>0&&shot("eq-"+String(width)+"-"+String(style)));
            CHECK(press(*eqPage,"Graphic")&&!eqPage->isVisible());
            CHECK(click("Open master EQ")&&eqPage->isVisible());
            CHECK(press(*eqPage,"Close"));
            CHECK(click("section2")&&cab->isVisible());
            CHECK(cab->getY()>0&&shot("cab-"+String(width)+"-"+String(style)));
            CHECK(press(*cab,"dualPage")&&rig->isVisible()&&!cab->isVisible());
            CHECK(rig->getY()>0&&shot("dual-"+String(width)+"-"+String(style)));
            CHECK(press(*rig,"openRoom")&&cab->isVisible()&&!rig->isVisible());
            CHECK(press(*cab,"dualPage")&&press(*rig,"openMics"));
            CHECK(press(*cab,"closePower"));
        }
        static_cast<Panel&>(view).setStyle(0);
        CHECK(click("section0")&&click("Catalog")&&graph->isVisible()&&press(*graph,"cancel")&&press(*graph,"done"));
        CHECK(click("effect5")&&graph->isVisible());
        CHECK(shot("drive-"+String(width))&&press(*graph,"done"));
        CHECK(click("section4")&&click("Board")&&graph->isVisible()&&press(*graph,"done"));
        CHECK(click("effect10")&&graph->isVisible()&&press(*graph,"done"));
        CHECK(click("section1"));
        for(auto id:{"Power amp","Response","Drums","Scenes","cal","tune","Save preset","Presets"}){
            String key(id);
            String panel=key=="Power amp"?"powerView":key=="Response"?"response":
                         key=="Drums"?"drumEditor":key=="Scenes"?"sceneBank":key=="tune"?"tuner":key=="cal"?"calibration":"library";
            auto* target=view.findChildWithID(panel);
            CHECK(target&&click(id)&&target->isVisible());
            if(key=="Power amp")CHECK(press(*target,"ironPage"));
            if(key=="Scenes"){
                CHECK(press(*target,"liveStage"));
                auto* stage=view.findChildWithID("stage");CHECK(stage&&stage->isVisible());
                CHECK(stage->keyPressed(KeyPress(KeyPress::escapeKey))&&!stage->isVisible());
            }
            target->setVisible(false);
        }
        auto* lib=view.findChildWithID("library");
        const auto start=p.getCurrentProgram();
        CHECK(click("Next preset")&&p.getCurrentProgram()!=start&&lib->isVisible());
        CHECK(lib->keyPressed(KeyPress(KeyPress::escapeKey))&&p.getCurrentProgram()==start);
        CHECK(click("Previous preset")&&p.getCurrentProgram()!=start&&lib->isVisible());
        CHECK(lib->keyPressed(KeyPress(KeyPress::escapeKey))&&p.getCurrentProgram()==start);
        auto* full=view.findChildWithID("Full chain");
        CHECK(full->isVisible()&&!p.route().advanced);
        MemoryBlock before,after;p.getStateInformation(before);
        for(int page:{0,1,2,3,4,1}){
            const auto key="section"+String(page);
            auto* button=dynamic_cast<Button*>(view.findChildWithID(key));
            CHECK(button&&view.getComponentAt(button->getBounds().getCentre())==button);
            CHECK(click(key)&&button->getToggleState());
            CHECK(view.getComponentAt(full->getBounds().getCentre())==full);
            CHECK(click("Full chain")&&graph->isVisible()&&!p.route().advanced);
            if(page==1)CHECK(shot("standard-"+String(width)));
            CHECK(press(*graph,"done")&&button->getToggleState());
            CHECK((page==2)==cab->isVisible()&&(page==3)==eqPage->isVisible());
            CHECK(click(key)&&button->getToggleState());
        }
        CHECK(click("section2")&&press(*cab,"roomPage"));
        CHECK(click("Full chain")&&press(*graph,"done")&&cab->isVisible());
        CHECK(dynamic_cast<PowerView*>(cab)->currentTab()==2);
        CHECK(press(*cab,"dualPage")&&click("Full chain")&&press(*graph,"done"));
        CHECK(rig->isVisible()&&rig->getY()>0&&click("section1"));
        p.getStateInformation(after);CHECK(before==after);
        legacyMode(true);CHECK(click("Full chain")&&p.route().advanced);
        CHECK(!p.parallel.enabled()&&press(*graph,"done")&&!graph->isVisible());
        CHECK(click("section1")&&!graph->isVisible()&&p.route().advanced);
        CHECK(click("Full chain")&&graph->isVisible());
        auto onTop=[&](Component* panel){
            auto* at=view.getComponentAt(view.getLocalBounds().getCentre());
            return panel==at||panel->isParentOf(at);
        };
        CHECK(press(*graph,"master")&&eqPage->isVisible()&&onTop(eqPage));
        CHECK(press(*eqPage,"Close")&&onTop(graph));
        graph->focusBlock(Route::Amplifier);CHECK(press(*graph,"split")&&p.matrix.active());
        CHECK(shot("paths-"+String(width)));
        CHECK(press(*graph,"done")&&shot("two-"+String(width)));
        CHECK(click("Full chain")&&p.matrix.active()&&graph->isVisible());
        for(int i:{14,7,8,6}){
            CHECK(graph->isVisible()&&onTop(graph));
            graph->editBlock(0,i);
            if(i==8||i==6){
                CHECK(!graph->isVisible()&&full->isVisible()&&full->getX()<view.getWidth()/8);
                CHECK(!view.findChildWithID("section1")->isVisible());
                if(i==8){
                    CHECK(click("Open master EQ")&&onTop(eqPage)&&press(*eqPage,"Close"));
                    CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey)));
                }else {
                    CHECK(shot("chain-amp-"+String(width)));
                    CHECK(click("Full chain"));
                }
            }else{
                auto* panel=i==7?cab:eqPage;
                CHECK(panel->isVisible()&&onTop(panel));
                if(i==7){
                    CHECK(press(*cab,"dualPage")&&onTop(rig));
                    auto* close=dynamic_cast<Button*>(rig->findChildWithID("closeRig"));
                    CHECK(close&&close->getButtonText()=="< Chain");
                    CHECK(press(*rig,"openMics")&&onTop(cab));
                }
                auto* back=dynamic_cast<Button*>(panel->findChildWithID(i==7?"closePower":"Close"));
                CHECK(back&&back->getButtonText()=="< Chain");
                CHECK(press(*panel,i==7?"closePower":"Close"));
            }
            CHECK(graph->isVisible()&&onTop(graph)&&p.matrix.active());
        }
        CHECK(press(*graph,"undo")&&!p.matrix.active());
        CHECK(press(*graph,"done")&&!graph->isVisible()&&shot("strip-"+String(width)));
        CHECK(standard()&&!p.route().advanced);
        CHECK(click("section1")&&click("Language")&&uiRussian()!=originalLanguage);
        CHECK(languageFile().loadFileAsString().trim()=="ru");
        CHECK(shot("ru-"+String(width)));
        if(width==990){
            CHECK(click("section0")&&shot("ru-pedals")&&click("Catalog")&&shot("ru-effects"));
            CHECK(press(*graph,"done")&&click("section4")&&shot("ru-post"));
            CHECK(click("section1")&&click("Amp / NAM")&&shot("ru-picker")&&press(*rig,"closeRig"));
            CHECK(click("Full chain"));graph->focusBlock(Route::Amplifier);CHECK(shot("ru-chain")&&press(*graph,"edit")&&shot("ru-node"));
            CHECK(click("Full chain")&&press(*graph,"split")&&shot("ru-mixer"));
            CHECK(shot("ru-paths")&&press(*graph,"undo"));
            CHECK(press(*graph,"done"));
            CHECK(click("section2")&&shot("ru-cab")&&press(*cab,"dualPage")&&shot("ru-dual"));
            CHECK(press(*rig,"openRoom")&&shot("ru-room"));
            CHECK(click("section1")&&click("Drums")&&shot("ru-beats"));
            view.findChildWithID("drumEditor")->setVisible(false);
            CHECK(click("Scenes")&&shot("ru-scenes"));
            CHECK(press(*view.findChildWithID("sceneBank"),"liveStage")&&shot("ru-stage"));
            CHECK(press(*view.findChildWithID("stage"),"stageDone"));
            CHECK(click("Presets")&&shot("ru-library")&&lib->keyPressed(KeyPress(KeyPress::escapeKey)));
            CHECK(click("Save preset")&&shot("ru-save")&&lib->keyPressed(KeyPress(KeyPress::escapeKey)));
        }
        CHECK(click("section3")&&shot("ru-eq-"+String(width)));
        if(width==990){
            CHECK(press(*eqPage,"Graphic")&&shot("ru-graphic")&&click("Open master EQ"));
            CHECK(press(*eqPage,"Dynamic EQ")&&shot("ru-dynamic")&&press(*eqPage,"Multiband")&&shot("ru-comp"));
        }
        CHECK(!eqPage->findChildWithID("Language")->isVisible()&&click("Language")&&uiRussian()==originalLanguage);
        CHECK(press(*eqPage,"Close"));
    }
    RigSetup setup;setup.nam=true;
    const char* model=R"({"version":"0.5.4","architecture":"Linear","sample_rate":48000,"config":{"receptive_field":1,"bias":false},"weights":[0.85]})";
    setup.files[2].name=String::fromUTF8("Studio Lead  •  4x12 Vintage.nam");
    setup.files[2].bytes.append(model,std::strlen(model));
    CHECK(p.configureRig(setup)&&click("section1"));
    auto* deck=view.findChildWithID("toneDeck");
    CHECK(deck&&deck->isVisible()&&deck->getTitle()==setup.files[2].name);
    CHECK(!deck->findChildWithID("Pin pack")->isVisible());
    for(int width:{720,990,1536}){
        view.setSize(width,roundToInt(width*1192./1536.));
        for(int style=0;style<3;++style){
            static_cast<Panel&>(view).setStyle(style);
            for(auto name:{"Amp / NAM","Full chain"}){
                auto* key=view.findChildWithID(name);
                CHECK(key&&key->isVisible()&&!key->getBounds().intersects(deck->getBounds()));
                CHECK(view.getComponentAt(key->getBounds().getCentre())==key);
            }
            CHECK(press(*deck,"Choose model")&&rig->isVisible()&&press(*rig,"closeRig"));
            if(width==990&&!style)CHECK(shot("local-nam"));
        }
    }
    static_cast<Panel&>(view).setStyle(0);view.setSize(990,768);
    legacyMode(true);CHECK(click("Full chain")&&graph->isVisible());
    graph->focusBlock(Route::Amplifier);CHECK(shot("chain-nam"));
    CHECK(press(*graph,"external")&&rig->isVisible());
    auto* chainCatalog=rig->findChildWithID("toneView");
    CHECK(chainCatalog&&chainCatalog->isVisible()&&press(*chainCatalog,"Done")&&!rig->isVisible()&&graph->isVisible());
    CHECK(!graph->findChildWithID("flowPicker")->isVisible()&&p.rig.setup().nam);
    CHECK(press(*graph,"done"));
    CHECK(press(*deck,"Built-in amp")&&!p.rig.setup().nam&&click("section1")&&!deck->isVisible());
    // Exercise every insertion family, then build, move and undo real nested paths.
    for(int width:{720,990,1536})for(bool ru:{false,true}){
        uiChoice().store(ru);
        const auto tag=String(width)+(ru?"-ru":"-en");
        view.setSize(width,roundToInt(width*1192./1536.));
        p.applyPreset(0,false);p.changeRoute({});
        CHECK(p.parallel.configure(ParallelState{})&&p.pedals.set({}));
        auto use=[&](String id){return press(*graph,id);};
        auto* pick=graph->findChildWithID("flowPicker");
        auto* ins=graph->findChildWithID("flowInspector");
        auto option=[&](String id){return press(*pick,id);};
        auto* port=dynamic_cast<Viewport*>(graph->findChildWithID("flowPort"));
        auto* canvas=port?dynamic_cast<FlowCanvas*>(port->getViewedComponent()):nullptr;
        CHECK(canvas&&pick&&ins&&click("Full chain")&&graph->isVisible());
        auto event=[&](Point<float> pt){
            auto t=Time::getCurrentTime();
            return MouseEvent(Desktop::getInstance().getMainMouseSource(),pt,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,canvas,canvas,t,pt,t,1,false);
        };
        auto tap=[&](Point<float> pt){auto e=event(pt);canvas->mouseDown(e);canvas->mouseUp(e);};
        auto drag=[&](int from,int dest){
            auto a=event(canvas->nodeCentre(from)),b=a.withNewPosition(canvas->gapCentre(dest));
            canvas->mouseDown(a);canvas->mouseDrag(b);canvas->mouseUp(b);
        };
        using N=FlowNode;
        auto initial=p.flowSnapshot();
        CHECK(shot("flow-"+tag)&&!p.matrix.active());
        tap(canvas->gapCentre(0));CHECK(pick->isVisible()&&shot("types-"+tag)&&use("cancel"));
        if(!ru&&width==990)for(auto& e:pedalGuide::entries){
            CHECK(use("add")&&option("flowGroup"+String(e.group)));
            CHECK(option(e.chain()?"flowNative"+String(e.block):"flowPedal"+String(e.type)));
            CHECK(p.matrix.active()&&p.flowSnapshot().count==initial.count+1&&use("undo")&&!p.matrix.active());
        }
        graph->focusBlock(Route::Amplifier);
        CHECK(use("split")&&p.matrix.active());
        auto f=p.flowSnapshot();
        int a=f.find(N::Split,0);
        CHECK(a>=0&&f.find(N::Mix,0)==a+3&&press(*ins,"soloB")&&p.flowSnapshot().mixers[0].solo==2);
        CHECK(press(*ins,"soloB")&&press(*ins,"invertA")&&p.flowSnapshot().mixers[0].invertA);
        CHECK(use("undo")&&!p.flowSnapshot().mixers[0].invertA&&use("redo")&&use("undo"));
        tap(canvas->gapCentre(a+3));
        CHECK(option("flowAmps")&&shot("sources-"+tag));
        auto* online=pick->findChildWithID("flowTONE3000");
        auto* local=pick->findChildWithID("flowNAM");
        CHECK(online&&local&&local->isVisible()&&online->isVisible()&&!local->getBounds().intersects(online->getBounds()));
        CHECK(pick->getComponentAt(online->getBounds().getCentre())==online);
        CHECK(option("flowTONE3000")&&chainCatalog->isVisible()&&shot("connect-"+tag));
        CHECK(press(*chainCatalog,"Done")&&pick->isVisible()&&!rig->isVisible()&&p.flowSnapshot().count==f.count);
        CHECK(option("flowAmp1"));
        CHECK(p.flowSnapshot().banks[1].head==1);
        auto* knob=dynamic_cast<Slider*>(ins->findChildWithID(spec[gain].key));
        CHECK(knob&&knob->isVisible());
        float firstGain=p.read(gain);knob->setValue(3.75,sendNotificationSync);
        CHECK(p.read(gain)==firstGain&&std::abs(p.flowSnapshot().banks[1].values[gain]-3.75f)<.1f);
        tap(canvas->nodeCentre(a+4));CHECK(shot("mix-"+tag));
        tap(canvas->gapCentre(a+4));
        CHECK(option("flowCabs")&&option("flowCab1"));
        int cabIndex=p.flowSnapshot().find(N::Native,1,Route::Cabinet);
        CHECK(cabIndex>=0&&use("replace")&&option("flowCab5")&&p.flowSnapshot().voices[1]==3);
        CHECK(use("split")&&use("fit")&&shot("nested-"+tag)&&use("fit"));
        CHECK(use("serial")&&p.flowSnapshot().find(N::Split,1)<0);
        CHECK(use("add")&&option("flowSplit")&&p.flowSnapshot().find(N::Split,1)>=0);
        CHECK(use("keepB")&&p.flowSnapshot().find(N::Split,1)<0);
        drag(cabIndex,0);
        CHECK(p.flowSnapshot().find(N::Native,1,Route::Cabinet)==0&&use("undo"));
        tap(canvas->gapCentre(a+1));
        CHECK(option("flowGroup"+String(pedalGuide::entries[pedalGuide::byType(Pedal::PingPong)].group)));
        CHECK(shot("models-"+tag)&&option("flowPedal"+String(Pedal::PingPong)));
        CHECK(use("guide")&&shot("guide-"+tag)&&use("starter"));
        CHECK(use("bypass")&&use("replace")&&option("flowPedal"+String(Pedal::Digital)));
        auto replaced=p.flowSnapshot().nodes[a+1];
        CHECK(replaced.kind==N::PedalFX&&!replaced.enabled&&replaced.pedal.type==Pedal::Digital);
        CHECK(use("duplicate")&&use("remove")&&use("done"));
    }
    uiChoice().store(false);
    std::cout<<"Insertion, drag, nested paths, independent gain, undo and replacement OK\n";
    std::cout<<"Unified controls in all skins, chain editors, shared language and preset compatibility OK\n";
}
