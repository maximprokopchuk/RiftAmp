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
    CHECK(p.modernLead->get()&&q.modernLead->get());
    p.prepareToPlay(48000,64);
    auto r=p.route();r.advanced=true;p.changeRoute(r);
    auto eq=p.masterEq.snapshot();eq.enabled=true;eq.bands[0].gain=-5;
    eq.curves[2].size=2;eq.curves[2].points={{{.18f,-4},{.6f,3}}};
    CHECK(p.masterEq.set(eq));
    p.powerStage.studio.values[StudioParameters::Iron]->setValueNotifyingHost(.42f);
    CHECK(p.saveScene(1,"Lead"));
    p.applyPreset(23,false);CHECK(p.saveScene(3,"Rhythm"));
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
    old["values"].getDynamicObject()->removeProperty("modernLead");
    CHECK(q.recall(old)&&!q.modernLead->get());
    CHECK(q.recall(data)&&q.modernLead->get());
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
    auto* fx=view.findChildWithID("pedals");
    auto* graph=dynamic_cast<GraphView*>(view.findChildWithID("graphView"));
    CHECK(cab&&eqPage&&graph&&fx&&rig);
    CHECK(!view.findChildWithID("Tools")&&!view.findChildWithID("chain"));
    CHECK(!view.findChildWithID("A / B")&&!view.findChildWithID("Compare"));
    auto* undo=view.findChildWithID("Undo");auto* redo=view.findChildWithID("Redo");
    CHECK(undo&&redo&&!undo->isEnabled()&&!redo->isEnabled());
    auto standard=[&]{return click("Full chain")&&press(*graph,"standard")&&press(*graph,"done");};
    CHECK(standard()&&!p.parallel.enabled());
    CHECK(!view.findChildWithID("Simple")&&!view.findChildWithID("Advanced"));
    CHECK(click("Power")&&p.read(power)==0);
    CHECK(shot("bypass")&&click("Restore power")&&p.read(power)==1);
    CHECK(!view.findChildWithID("Restore power")->isVisible());
    const bool originalLanguage=uiRussian();
    p.setCurrentProgram(0);
    CHECK(click("section1")&&p.modernLead->get());
    CHECK(click("Classic")&&!p.modernLead->get());
    p.write(gain,3.8f,true);
    CHECK(click("Undo")&&p.modernLead->get()&&!undo->isEnabled());
    CHECK(click("Redo")&&!p.modernLead->get()&&std::abs(p.read(gain)-3.8f)<.01f);
    CHECK(click("Modern Lead")&&p.modernLead->get());
    auto* strike=dynamic_cast<Button*>(view.findChildWithID("Strike"));
    CHECK(strike&&!strike->isVisible()&&!p.razorStrike->get());
    p.setCurrentProgram(34);
    CHECK(click("section1")&&!undo->isEnabled()&&!redo->isEnabled());
    CHECK(click("Strike")&&p.razorStrike->get());
    CHECK(click("Undo")&&!p.razorStrike->get()&&click("Redo")&&p.razorStrike->get());
    CHECK(shot("strike"));
    CHECK(click("Amp / NAM"));
    p.applyPreset(3,false);
    const auto cleanGain=p.read(gain);
    CHECK(press(*rig,"Razor Lead + Strike"));
    CHECK(p.ampModel->getIndex()==int(Head::Razor)&&p.read(channel)==2&&p.razorStrike->get());
    CHECK(p.read(gain)==cleanGain&&p.getCurrentProgram()==3&&shot("strike-selector"));
    CHECK(press(*rig,"Razor Lead + Strike")&&!p.razorStrike->get());
    rig->setVisible(false);
    p.applyPreset(34,false);
    CHECK(click("section1")&&click("Strike")&&p.razorStrike->get());
    auto lab=p.patch("Razor test");
    CHECK(q.recall(lab)&&q.razorStrike->get());
    CHECK(q.recall(old)&&!q.razorStrike->get());
    CHECK(p.saveScene(0,"Strike"));
    MemoryBlock saved;p.getStateInformation(saved);
    q.setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(q.razorStrike->get()&&q.modernLead->get());
    q.setStateInformation(saved.getData(),int(saved.getSize())-1);
    CHECK(!q.razorStrike->get()&&q.modernLead->get());
    CHECK(q.recallScene(0)&&q.razorStrike->get());
    view.setSize(720,559);
    CHECK(click("Full chain")&&press(*graph,"advanced")&&press(*graph,"done"));
    CHECK(click("section1")&&strike->isVisible());
    for(auto name:{"Amp / NAM","Classic","Modern Lead","Response","Power amp","Amp bypass"}){
        auto* other=view.findChildWithID(name);
        CHECK(other&&!strike->getBounds().intersects(other->getBounds()));
    }
    CHECK(shot("strike-advanced"));
    // Host automation can change the head between UI timer ticks.
    *p.ampModel=0;
    CHECK(view.createComponentSnapshot(view.getLocalBounds()).isValid());
    CHECK(!strike->isVisible()&&p.razorStrike->get());
    *p.ampModel=int(Head::Razor);
    CHECK(view.createComponentSnapshot(view.getLocalBounds()).isValid());
    CHECK(strike->isVisible()&&strike->getToggleState());
    CHECK(click("Strike")&&!p.razorStrike->get());
    CHECK(click("Strike")&&standard());
    p.setCurrentProgram(0);
    CHECK(click("section1")&&!strike->isVisible()&&!p.razorStrike->get());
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
        CHECK(click("section0")&&click("Catalog")&&fx->isVisible());fx->setVisible(false);
        CHECK(click("effect5")&&fx->isVisible());
        CHECK(shot("drive-"+String(width)));fx->setVisible(false);
        CHECK(click("section4")&&click("Board")&&fx->isVisible());fx->setVisible(false);
        CHECK(click("effect10")&&fx->isVisible());fx->setVisible(false);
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
        CHECK(click("Full chain")&&press(*graph,"advanced")&&p.route().advanced);
        CHECK(!p.parallel.enabled()&&press(*graph,"done")&&!graph->isVisible());
        CHECK(click("section1")&&!graph->isVisible()&&p.route().advanced);
        CHECK(click("Full chain")&&graph->isVisible());
        auto onTop=[&](Component* panel){
            auto* at=view.getComponentAt(view.getLocalBounds().getCentre());
            return panel==at||panel->isParentOf(at);
        };
        CHECK(press(*graph,"master")&&eqPage->isVisible()&&onTop(eqPage));
        CHECK(press(*eqPage,"Close")&&onTop(graph));
        CHECK(press(*graph,"split")&&p.parallel.enabled());
        CHECK(press(*graph,"mixer")&&shot("paths-"+String(width)));
        CHECK(press(*graph,"done")&&shot("two-"+String(width)));
        CHECK(click("Full chain")&&p.parallel.enabled()&&graph->isVisible());
        for(int i:{12,13,14,7,8,6,1,5,10}){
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
                auto* panel=i==7?cab:i==14?eqPage:fx;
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
            CHECK(graph->isVisible()&&onTop(graph)&&p.parallel.enabled());
        }
        CHECK(press(*graph,"split")&&!p.parallel.enabled());
        CHECK(press(*graph,"done")&&!graph->isVisible()&&shot("strip-"+String(width)));
        CHECK(standard()&&!p.route().advanced);
        CHECK(click("section1")&&click("Language")&&uiRussian()!=originalLanguage);
        CHECK(languageFile().loadFileAsString().trim()=="ru");
        CHECK(shot("ru-"+String(width)));
        if(width==990){
            CHECK(click("section0")&&shot("ru-pedals")&&click("Catalog")&&shot("ru-effects"));
            CHECK(press(*fx,"Close")&&click("section4")&&shot("ru-post"));
            CHECK(click("section1")&&click("Amp / NAM")&&shot("ru-picker")&&press(*rig,"closeRig"));
            CHECK(click("Full chain")&&shot("ru-chain")&&press(*graph,"edit")&&shot("ru-node"));
            CHECK(click("Full chain")&&press(*graph,"split")&&shot("ru-mixer"));
            CHECK(press(*graph,"mixer")&&shot("ru-paths")&&press(*graph,"split"));
            CHECK(press(*graph,"standard")&&press(*graph,"done"));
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
    CHECK(click("Full chain")&&press(*graph,"advanced")&&graph->isVisible());
    CHECK(shot("chain-nam"));
    CHECK(press(*graph,"external")&&rig->isVisible()&&press(*rig,"closeRig")&&graph->isVisible());
    CHECK(press(*graph,"standard")&&press(*graph,"done"));
    CHECK(press(*deck,"Built-in amp")&&!p.rig.setup().nam&&click("section1")&&!deck->isVisible());
    std::cout<<"Unified controls in all skins, chain editors, shared language and preset compatibility OK\n";
}
