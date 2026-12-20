#include "../Source/Rift.cpp"
#include "../Source/PowerView.h"
#include "../Source/RigView.h"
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
    rift::RigView mixer(p);
    view.openDual=[&]{mixer.open(1);};
    mixer.openMics=[&]{view.open(1);};
    mixer.openRoom=[&]{view.open(2);};
    auto press=[&](Component& parent,String id){
        auto* button=dynamic_cast<TextButton*>(parent.findChildWithID(id));
        if(!button||!button->isVisible()||!button->isEnabled()||!button->onClick)return false;
        button->onClick();return true;
    };
    auto click=[&](String id){return press(view,id);};
    auto label=[](Component& parent,String id){
        auto* b=dynamic_cast<Button*>(parent.findChildWithID(id));
        return b?b->getButtonText():String();
    };
    auto fits=[](Component& parent){
        for(auto* child:parent.getChildren())if(child->isVisible()){
            if(!parent.getLocalBounds().contains(child->getBounds())||child->getBounds().isEmpty())return false;
        }
        return true;
    };
    auto slide=[](Component& parent,String id,double value){
        auto* s=dynamic_cast<Slider*>(parent.findChildWithID(id));
        if(!s||!s->isVisible())return false;
        s->setValue(value,sendNotificationSync);
        return true;
    };
    auto capture=[&](String name){
        Component& top=mixer.isVisible()?static_cast<Component&>(mixer):static_cast<Component&>(view);
        auto im=top.createComponentSnapshot(top.getLocalBounds());
        FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile("build-out/"+name+".png"));
        stream.setPosition(0);stream.truncate();
        return PNGImageFormat().writeImageToStream(im,stream);
    };
    for(int w:{720,990,1536}){
        int h=w==720?559:w==990?768:1190;
        rift::uiChoice().store(w==720);
        view.setSize(w,h);mixer.setSize(w,h);
        mixer.applyTheme(rift::Theme::get(w==720?1:0));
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
        CHECK(!click("micPage"));view.open(1);
        CHECK(label(view,"micPage")==rift::uiText("Model","Модель"));
        if(w==720){
            view.setSize(720,480);mixer.setSize(720,480);
            CHECK(fits(view)&&click("chooseCab")&&fits(view)&&click("closePower")&&view.isVisible());
            CHECK(click("dualPage")&&fits(mixer)&&press(mixer,"openRoom")&&fits(view)&&click("micPage"));
            view.setSize(w,h);mixer.setSize(w,h);
        }
        CHECK(click("resetPower")&&click("chooseCab"));
        CHECK(capture("cab-gallery-"+String(w)));
        CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&view.isVisible());
        CHECK(click("previousCab")&&bank.snapshot().voice==3);
        CHECK(capture("cab-aurora-"+String(w)));
        for(int i=0;i<6;++i){
            CHECK(click("nextCab"));
            CHECK(bank.snapshot().voice==(i<3?0:i-2));
            if(i<3)CHECK(p.read(rift::cabType)==i);
            CHECK(rift::CabArt::image(i).isValid());
        }
        CHECK(click("chooseCab")&&click("powerOption4")&&bank.snapshot().voice==2);
        // Basalt: cone centres are at 30% and 68%, radius 15% of the photo.
        drag(146,305,123,335);
        drag(358,305,336,355);
        auto snap=bank.snapshot();
        CHECK(snap.dynamicPosition>65&&snap.dynamicPosition<66);
        CHECK(snap.dynamicDistance>16&&snap.dynamicDistance<17);
        CHECK(snap.ribbonPosition>25&&snap.ribbonPosition<27);
        CHECK(snap.ribbonDistance>26&&snap.ribbonDistance<27);
        CHECK(click("micType2")&&bank.snapshot().studio.micA==2);
        CHECK(click("micType7")&&bank.snapshot().studio.micB==3);
        CHECK(capture("mics-"+String(w)));
        CHECK(slide(view,"lowCut",88)&&p.read(rift::lowCut)==88);
        CHECK(slide(view,"highCut",6300)&&p.read(rift::highCut)==6300);
        CHECK(slide(view,"space",4)&&std::abs(p.read(rift::space)-4)<.01f);
        CHECK(slide(view,"mic",7)&&std::abs(p.read(rift::mic)-7)<.01f);
        auto saved=bank.snapshot();
        CHECK(click("dualPage")&&mixer.isVisible()&&!view.isVisible());
        auto* box=dynamic_cast<ComboBox*>(mixer.findChildWithID("sourceB"));
        CHECK(box&&box->getNumItems()>=6);
        box->setSelectedId(3,sendNotificationSync);
        CHECK(p.rig.setup().b==2&&!p.rig.setup().dual);
        CHECK(press(mixer,"enablePair")&&p.rig.setup().dual);
        auto* left=dynamic_cast<ComboBox*>(mixer.findChildWithID("sourceA"));
        CHECK(left);
        for(int a:{1,2,3,5,6,7})for(int b:{1,2,3,5,6,7}){
            left->setSelectedId(a,sendNotificationSync);
            box->setSelectedId(b,sendNotificationSync);
            auto state=p.rig.setup();
            CHECK(state.a==a-1&&state.b==b-1&&state.dual&&!state.singleIR);
            auto* audio=p.rig.acquire();
            CHECK(audio&&audio->hasCab);
            for(float blend:{0.f,.5f,1.f}){
                float energy=0;
                for(int n=0;n<512;++n){
                    float x=audio->cabinetSignal(n?0.f:.5f,0,.4f,blend);energy+=x*x;
                }
                CHECK(std::isfinite(energy)&&energy>0);
            }
            p.rig.release();
        }
        left->setSelectedId(1,sendNotificationSync);box->setSelectedId(3,sendNotificationSync);
        CHECK(slide(mixer,"lowCut",92)&&p.read(rift::lowCut)==92);
        CHECK(slide(mixer,"cabBlend",47)&&std::abs(p.cabBlend->get()-47)<.01f);
        CHECK(press(mixer,"autoAlign")&&p.rig.setup().align);
        const auto polarity=p.rig.status().inverted;
        CHECK(press(mixer,"invertB")&&p.rig.status().inverted!=polarity);
        CHECK(slide(mixer,"offsetIR",1.25)&&p.rig.setup().offsetMs==1.25);
        CHECK(press(mixer,"resetPhase")&&!p.rig.status().inverted&&!p.rig.status().shift&&!p.rig.setup().align);
        CHECK(press(mixer,"autoAlign"));
        CHECK(capture("cab-dual-"+String(w)));
        CHECK(press(mixer,"cabSwitch")&&!p.enabledBlock(rift::Route::Cabinet));
        CHECK(!dynamic_cast<TextButton*>(mixer.findChildWithID("enablePair"))->getToggleState());
        {
            MemoryOutputStream wav;
            wav.write("RIFF",4);wav.writeInt(36+1024);wav.write("WAVEfmt ",8);wav.writeInt(16);
            wav.writeShort(1);wav.writeShort(1);wav.writeInt(48000);wav.writeInt(96000);
            wav.writeShort(2);wav.writeShort(16);wav.write("data",4);wav.writeInt(1024);
            for(int i=0;i<512;i++)wav.writeShort(i==0?8192:0);
            TemporaryFile file(".wav");
            CHECK(file.getFile().replaceWithData(wav.getData(),wav.getDataSize()));
            CHECK(press(mixer,"openMics")&&view.loadIR(file.getFile()));
            CHECK(!p.rig.setup().dual&&p.rig.setup().singleIR&&p.rig.setup().a==3);
            CHECK(!click("micType2")&&slide(view,"lowCut",86));
            CHECK(capture("cab-wave-"+String(w)));
            CHECK(click("singleCab")&&!p.rig.setup().singleIR&&!p.rig.setup().files[0].bytes.isEmpty());
            CHECK(bank.snapshot().sameMics(saved)&&!p.enabledBlock(rift::Route::Cabinet));
            CHECK(click("chooseCab"));
            auto* embedded=dynamic_cast<ComboBox*>(view.findChildWithID("userIR"));CHECK(embedded);
            embedded->setSelectedId(1,sendNotificationSync);
            CHECK(p.rig.setup().singleIR&&!p.rig.setup().dual);
            MemoryOutputStream state;p.rig.write(state);
            MemoryInputStream input(state.getData(),state.getDataSize(),false);
            rift::ExternalRig restored;restored.restore(&input);
            CHECK(restored.setup().singleIR&&!restored.setup().dual);
            auto* audio=restored.acquire();
            CHECK(audio&&audio->hasCab);
            CHECK(audio->cabinetSignal(1,0,1,1)>0&&audio->cabinetSignal(1,1,0,0)>0);
            restored.release();
            CHECK(click("chooseCab")&&click("powerOption4")&&!p.rig.setup().singleIR);
            CHECK(click("chooseCab"));
            auto* list=dynamic_cast<ComboBox*>(view.findChildWithID("userIR"));
            CHECK(list&&list->getNumItems()>=2);list->setSelectedId(2,sendNotificationSync);
            CHECK(p.rig.setup().singleIR&&click("dualPage"));
            CHECK(press(mixer,"enablePair")&&p.rig.setup().dual&&!p.rig.setup().singleIR);
            box->setSelectedId(9,sendNotificationSync);
            CHECK(p.rig.setup().b==3&&p.rig.setup().files[1].bytes==p.rig.setup().files[0].bytes);
            box->setSelectedId(3,sendNotificationSync);
            CHECK(mixer.loadFile(0,file.getFile()));
            CHECK(rift::AssetList::update(file.getFile(),true)&&file.getFile().existsAsFile());
            CHECK(!p.enabledBlock(rift::Route::Cabinet)&&p.rig.setup().a==3);
        }
        CHECK(press(mixer,"openRoom")&&view.isVisible()&&!mixer.isVisible());
        CHECK(p.rig.setup().dual&&click("cabSwitch")&&p.enabledBlock(rift::Route::Cabinet));
        CHECK(click("dualPage")&&press(mixer,"openMics")&&!click("chooseCab"));
        CHECK(capture("cab-single-"+String(w)));
        CHECK(click("singleCab")&&!p.rig.setup().dual&&p.rig.setup().b==2);
        CHECK(bank.snapshot().sameMics(saved)&&p.rig.setup().a==3&&!p.rig.setup().files[0].bytes.isEmpty());
        CHECK(p.configureRig({}));
        mixer.open(0);CHECK(fits(mixer)&&capture("amp-nam-"+String(w)));
        auto* shelf=mixer.findChildWithID("namLibrary");auto* web=mixer.findChildWithID("toneView");
        CHECK(shelf&&web&&press(mixer,"myNAM")&&shelf->isVisible()&&fits(*shelf));
        CHECK(capture("nam-shelf-"+String(w))&&press(*shelf,"browseTones")&&web->isVisible()&&fits(*web));
        CHECK(capture("tone-entry-"+String(w)));
        CHECK(press(*web,"Done")&&!web->isVisible()&&shelf->isVisible());
        CHECK(press(*shelf,"closeLibrary")&&!shelf->isVisible()&&mixer.isVisible());
        CHECK(press(mixer,"browseTones")&&web->isVisible()&&press(*web,"Done")&&mixer.isVisible());
        CHECK(press(mixer,"closeRig"));
        mixer.openLibrary();CHECK(press(*shelf,"closeLibrary")&&!mixer.isVisible());
        mixer.openCatalog(false);CHECK(press(*web,"Done")&&!mixer.isVisible());
        set(Studio::Early,39);set(Studio::Size,7);
        set(Studio::Ambience,24);set(Studio::Damping,44);
        CHECK(click("roomPage"));CHECK(capture("room-"+String(w)));
        set(Studio::Grid,47);set(Studio::Supply,38);set(Studio::Recovery,100);set(Studio::Iron,42);
        view.open(0);CHECK(click("ironPage"));CHECK(capture("iron-"+String(w)));
        MemoryBlock studio;
        {MemoryOutputStream state(studio,false);bank.studio.write(state);}
        CHECK(int(studio.getSize())==Studio::stateBytes);
        CHECK(click("resetPower")&&bank.snapshot().studio.iron==0&&bank.snapshot().studio.early==39);
        view.open(2);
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
        CHECK(click("chooseCab")&&click("powerOption2")&&p.read(rift::cabType)==2);
        view.open(3);
        CHECK(click("powerPage"));CHECK(click("resetPower"));CHECK(click("closePower"));
        CHECK(!view.isVisible());
        view.open(1);
        CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&!view.isVisible());
    }
    // Reopening an editor preserves a session preview, without its account.
    // An injected transport never leaves this process, even on regression.
    {
        auto setup=p.rig.setup();
        const String data=R"({"version":"0.5.4","architecture":"Linear","sample_rate":48000,"config":{"receptive_field":1,"bias":false},"weights":[0.5]})";
        setup.files[2]={"Preview",{data.toRawUTF8(),data.getNumBytesAsUTF8()},true,{15,1,"1","Test","Current"}};
        setup.nam=true;CHECK(p.configureRig(setup));
        auto fake=[](const rift::t3k::Request&)->rift::t3k::Reply{
            const String reply=R"({"device_code":"test","user_code":"TEST-CODE","interval":600,"expires_in":600})";
            return {200,{reply.toRawUTF8(),reply.getNumBytesAsUTF8()},{}};
        };
        auto wait=[](auto ready){
            for(int n=0;n<50;n++){
                Thread::sleep(20);Timer::callPendingTimersSynchronously();
                if(ready())return true;
            }
            return false;
        };
        rift::ToneView demo(p,rift::t3k::Client(fake));demo.setSize(720,559);
        bool signedOut=false,back=false,returned=false;
        demo.onSignOut=[&]{signedOut=true;};demo.onBack=[&]{back=true;};demo.onReturnToAmp=[&]{returned=true;};
        auto* key=dynamic_cast<TextEditor*>(demo.findChildWithID("clientId"));CHECK(key);
        for(int close=0;close<2;++close){
            demo.openFromLibrary(Colours::orange);key->setText("test-public");
            CHECK(press(demo,"Connect")&&key->isEmpty());
            CHECK(wait([&]{return demo.findChildWithID("Open activation page")->isVisible();}));
            CHECK(press(demo,close?"Done":"Sign out"));
            CHECK(wait([&]{return demo.findChildWithID("Connect")->isEnabled();}));
            CHECK(!signedOut&&p.rig.currentTone().pack==15);
        }
        CHECK(back&&!returned&&!demo.isVisible());
        demo.open(Colours::orange,false,true);CHECK(press(demo,"Done")&&returned);
    }
    std::cout<<"Cabinet sources, draggable mics, polarity, model navigation and offline sign-in cancellation OK\n";
}
