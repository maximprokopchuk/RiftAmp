#include "../Source/Rift.cpp"
#include "../Source/DrumView.h"
#include <iostream>
#define CHECK(v) do{if(!(v)){std::cerr<<"Drum editor check failed at "<<__LINE__<<std::endl;return 1;}}while(false)
int main(){
    using namespace juce;
    using namespace rift;
    ScopedJuceInitialiser_GUI gui;
    uiChoice().store(false);
    Processor p;
    p.prepareToPlay(48000,512);
    DrumView view(p);
    view.setSize(990,768);view.open();
    auto* surface=view.findChildWithID("drumGrid");
    CHECK(surface && surface->isVisible());
    auto press=[&](const char* id){
        auto* b=dynamic_cast<Button*>(surface->findChildWithID(id));
        if(!b||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto capture=[&](const char* name){
        auto im=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/"+String(name)+".png"));
        out.setPosition(0);out.truncate();
        return PNGImageFormat().writeImageToStream(im,out);
    };
    CHECK(!p.drums.edited(0)&&capture("drums-default"));
    CHECK(press("drumPLAY")&&p.drumPlay->get());
    CHECK(press("drumDoublekick")&&press("drumFill")&&press("drumLivekit"));
    CHECK(p.drums.edited(0)&&p.drums.mixer().pack()==DrumMix::live().pack());
    p.drumStep=15;
    view.open();
    CHECK(capture("drums"));
    auto* kick=surface->findChildWithID("Kick");
    CHECK(kick&&kick->getTitle()=="Kick");
    uiChoice().store(true);view.open();
    CHECK(kick->getTitle()==String::fromUTF8("Бочка")&&capture("drums-ru"));
    uiChoice().store(false);view.open();
    CHECK(kick->getTitle()=="Kick");
    auto before=p.drums.phrase(0);
    CHECK(press("drumBreakdown")&&press("drumUndo")&&before==p.drums.phrase(0));
    CHECK(press("drumVariation")&&press("drumClear"));
    CHECK(p.drums.phrase(0)==DrumPhrase{});
    for(int width:{720,990,1536}){
        view.setSize(width,roundToInt(width*768./990));
        auto gesture=[&](float x,float y,float end){
            auto pos=surface->getLocalPoint(&view,Point<float>{x,y}*(width/990.f));
            auto ev=MouseEvent(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::leftButtonModifier,
                    1,0,0,0,0,surface,surface,Time::getCurrentTime(),pos,Time::getCurrentTime(),1,end!=x);
            surface->mouseDown(ev);
            if(end!=x)surface->mouseDrag(ev.withNewPosition(Point<float>{end,y}));
            surface->mouseUp(ev);
        };
        CHECK(press("drumAccent"));
        gesture(170,200,953);
        for(int i=0;i<32;++i)CHECK(p.drums.phrase(0).get(0,i)==3);
        gesture(140,200,140);CHECK(p.drums.phrase(0).muted==1);
        CHECK(press("drumUndo")&&press("drumUndo")&&p.drums.phrase(0)==DrumPhrase{});
    }
    view.setSize(720,559);
    p.chooseSkin(1);
    CHECK(press("drumResetbeat")&&press("drumDoublekick")&&press("drumFill")&&capture("drums-small"));
    auto* tempo=dynamic_cast<Slider*>(surface->findChildWithID("BPM"));
    auto* volume=dynamic_cast<Slider*>(surface->findChildWithID("Level"));
    auto* room=dynamic_cast<Slider*>(surface->findChildWithID("Room"));
    auto* selector=dynamic_cast<ComboBox*>(surface->findChildWithID("drumPattern"));
    CHECK(tempo&&volume&&room&&selector);
    tempo->setValue(173,sendNotificationSync);
    volume->setValue(47,sendNotificationSync);
    room->setValue(83,sendNotificationSync);
    CHECK(p.bpm->get()==173&&p.kitVolume->get()==47&&p.drums.mixer().value[DrumMix::Room]==83);
    auto previous=p.drums.phrase(0);
    selector->setSelectedId(2,sendNotificationSync);CHECK(p.beat->getIndex()==1&&!p.drums.edited(1));
    CHECK(press("drumClear")&&p.drums.edited(1));
    selector->setSelectedId(1,sendNotificationSync);CHECK(p.drums.phrase(0)==previous);
    CHECK(press("drumErase"));
    MemoryOutputStream state;p.drums.write(state);
    MemoryInputStream input(state.getData(),state.getDataSize(),false);
    Drums restored;
    restored.restore(&input);
    CHECK(restored.phrase(0)==previous&&restored.phrase(1)==DrumPhrase{});
    CHECK(restored.mixer().pack()==p.drums.mixer().pack());
    CHECK(press("drumPLAY")&&!p.drumPlay->get());
    CHECK(press("drumClose")&&!view.isVisible());
    PracticeBar bar(p);bar.applyTheme(p.palette());
    auto* beat=dynamic_cast<ComboBox*>(bar.findChildWithID("rhythmPattern"));
    auto* click=dynamic_cast<Button*>(bar.findChildWithID("rhythmClick"));
    auto* play=dynamic_cast<Button*>(bar.findChildWithID("rhythmPlay"));
    auto* bpm=dynamic_cast<Slider*>(bar.findChildWithID("rhythmTempo"));
    CHECK(beat&&click&&play&&bpm);
    for(auto width:{545,670,753,1168}){
        bar.setSize(width,roundToInt(width*92./1168));
        for(auto* a:bar.getChildren()){
            CHECK(bar.getLocalBounds().contains(a->getBounds())&&a->getWidth()>=43);
            for(auto* b:bar.getChildren())CHECK(a==b||!a->getBounds().intersects(b->getBounds()));
        }
        auto im=bar.createComponentSnapshot(bar.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/rhythm-"+String(width)+".png"));
        out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));
    }
    beat->setSelectedId(3,sendNotificationSync);
    play->setToggleState(true,sendNotificationSync);
    CHECK(p.drumPlay->get()&&bar.clockRunning()&&p.beat->getIndex()==2);
    click->onClick();CHECK(p.beat->getIndex()==numGrooves-1&&click->getToggleState());
    click->onClick();CHECK(p.beat->getIndex()==2&&p.drumPlay->get());
    auto song=p.drums.song();song.enabled=true;song.follow=true;
    CHECK(p.drums.changeSong(song));p.drums.setHost(DrumHost{true,true,151.25,4});
    bar.animate();CHECK(!bpm->isVisible()&&beat->getSelectedId()==numGrooves+1);
    click->onClick();CHECK(!p.drums.song().enabled&&p.drums.song().follow);
    click->onClick();CHECK(SongData::pack(p.drums.song())==SongData::pack(song)&&p.beat->getIndex()==2);
    beat->setSelectedId(1,sendNotificationSync);CHECK(!p.drums.song().enabled&&p.drums.song().follow);
    song.follow=false;CHECK(p.drums.changeSong(song));bar.animate();
    CHECK(bpm->isVisible()&&bpm->getValue()==173);
    view.setStandalone(true);view.openSong();
    auto* arranger=view.findChildWithID("drumSong");
    CHECK(arranger&&!arranger->findChildWithID("songFollowDAW")->isVisible());
    CHECK(!arranger->findChildWithID("DAW start")->isVisible());
    std::cout<<"Editor actions and scaled gestures OK\n";
}
