#include "../Source/Rift.cpp"
#include "../Source/StageView.h"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Stage failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    File build=File::getCurrentWorkingDirectory().getChildFile("build-out");
    File root=build.getChildFile("sets/"+Uuid().toString());
    auto owner=std::make_unique<Processor>();auto& p=*owner;
    p.prepareToPlay(48000,128);
    StageView view(p,root);
    auto press=[&](String id){
        auto* b=dynamic_cast<TextButton*>(view.findChildWithID("stage"+id));
        if(!b||!b->isEnabled()||!b->isVisible())return false;
        b->onClick();return true;
    };
    auto capture=[&](int w,String name){
        view.setSize(w,roundToInt(w*1192./1536.));
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(build.getChildFile(name+"-"+String(w)+".png"));
        out.setPosition(0);out.truncate();
        return PNGImageFormat().writeImageToStream(image,out);
    };
    view.setSize(990,768);view.open();
    CHECK(p.getCurrentProgram()==0&&!root.exists());
    CHECK(view.step(1)&&p.getCurrentProgram()==0&&!view.step(-1));
    CHECK(view.step(1)&&p.getCurrentProgram()==1);
    auto* list=dynamic_cast<ListBox*>(view.findChildWithID("stageList"));
    auto* field=dynamic_cast<TextEditor*>(view.findChildWithID("stageTitle"));
    auto* menu=dynamic_cast<ComboBox*>(view.findChildWithID("stageSound"));
    CHECK(list&&field&&menu);
    CHECK(press("Editset"));
    auto select=[&](int i){list->getModel()->returnKeyPressed(i);};
    const char* names[]={"Intro","Verse","Breakdown","Solo"};
    int patches[]={1,6,7,8};
    for(int i=0;i<4;i++){p.setCurrentProgram(patches[i]);CHECK(p.saveScene(i,names[i]));}
    CHECK(p.recallScene(1));
    File imported=root.getChildFile("Iron.rift");
    CHECK(Library::save(imported,p.patch("Glass Horizon")));
    select(2);
    view.filesDropped({imported.getFullPathName()},0,0);
    field->setText("Glass Horizon");
    CHECK(press("Updatesong"));
    CHECK(imported.deleteFile());
    field->setText("Afterglow");
    menu->setSelectedId(factory::first+5,sendNotificationSync);
    CHECK(press("+Addsong")&&list->getModel()->getNumRows()==6);
    CHECK(press("Moveup")&&press("Movedown"));
    CHECK(press("Remove")&&list->getModel()->getNumRows()==5&&press("Undo"));
    CHECK(list->getModel()->getNumRows()==6);
    select(2);
    CHECK(capture(990,"stage-edit"));
    CHECK(press("Editset")&&view.playSong(2)&&p.patchName()=="Glass Horizon");
    CHECK(p.activeScene()==1&&p.hasScene(3));
    CHECK(press("Scene3")&&p.activeScene()==2&&p.getCurrentProgram()==7);
    auto* activePad=dynamic_cast<TextButton*>(view.findChildWithID("stageScene3"));
    CHECK(activePad&&activePad->getToggleState()&&activePad->getButtonText()=="Breakdown");
    for(int w:{720,990,1536})CHECK(capture(w,"stage"));
    p.chooseSkin(1);view.open();
    CHECK(press("Scene4")&&p.patchName()=="Solo"&&capture(990,"stage-glacier"));
    p.chooseSkin(0);
    CHECK(view.step(1)&&p.getCurrentProgram()==5&&!p.hasScene(3)&&!press("Scene3"));
    CHECK(capture(990,"stage-factory"));
    CHECK(view.step(-1)&&p.hasScene(3)&&p.activeScene()==1);
    CHECK(view.playSong(5)&&p.getCurrentProgram()==4&&!view.step(1));
    CHECK(!view.playSong(6)&&!view.playSong(-1));
    StageView restored(p,root);
    CHECK(restored.step(-1)&&p.getCurrentProgram()==4&&restored.playSong(2));
    CHECK(p.patchName()=="Glass Horizon"&&p.hasScene(0));
    CHECK(p.recallScene(3)&&p.getCurrentProgram()==8);
    CHECK(press("Editset")&&press("Usecurrent")&&press("Updatesong"));
    CHECK(press("Undo")&&press("Editset"));
    bool openedScenes=false;
    view.showScenes=[&]{openedScenes=true;};
    uiChoice().store(true);view.open();
    CHECK(press("Editset"));
    auto savedTitle=field->getText();
    field->setText("Unsaved",false);
    select(3);
    CHECK(press("Scenes")&&!openedScenes&&view.isVisible());
    CHECK(press("Done")&&view.isVisible()&&field->getText()=="Unsaved");
    CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&field->getText()=="Unsaved");
    CHECK(press("Reload")&&field->getText()=="Unsaved");
    CHECK(capture(720,"stage-edit-ru"));
    CHECK(press("Discard")&&field->getText()==savedTitle);
    CHECK(press("Usecurrent")&&press("Editset")&&field->isVisible());
    CHECK(press("Discard")&&press("Editset")&&!field->isVisible());
    CHECK(press("Scenes")&&openedScenes&&!view.isVisible());
    uiChoice().store(false);
    StageSet set(root),second(root);
    CHECK(set.load()&&set.size()==6&&second.load());
    auto data=set.songs();data[0].title="Encore";CHECK(set.commit(data));
    CHECK(!second.commit(second.songs()));
    data[2].tone=data[2].tone.clone();
    data[2].tone.getDynamicObject()->setProperty("activeScene",9);
    CHECK(!set.commit(data));
    CHECK(!set.commit(StageSet::Rows(StageSet::limit+1)));
    File unsafe=root.getChildFile("deep.rift");
    CHECK(unsafe.replaceWithText(String::repeatedString("[",72)+String::repeatedString("]",72)));
    CHECK(StageSet::importTone(unsafe).isVoid());
    auto file=root.getChildFile("Stage/setlist.json");
    CHECK(file.replaceWithText("{broken"));
    CHECK(!set.load()&&set.size()==6&&!set.commit(set.songs()));
    CHECK(file.loadFileAsString()=="{broken");
    // Program 0 used to be Tectonic Rhythm. A mixed set must keep every
    // old number, including the two retired circuits, alongside the new bank.
    auto oldRoot=root.getChildFile("migration");
    StageSet mixed(oldRoot);CHECK(mixed.load());
    StageSet::Rows songs;
    for(int id=0;id<factory::end;++id)songs.push_back({"Song "+String(id),id,{}});
    CHECK(mixed.commit(songs));
    StageView migrated(p,oldRoot);migrated.setSize(990,768);migrated.open();
    for(int id=0;id<factory::end;++id){
        CHECK(migrated.playSong(id));
        CHECK(p.legacyTone()==(id<numPresets));
        CHECK(p.patchName()==(id<numPresets?presets[id]:id<factory::first?factory::v024::bank[id-numPresets].name:factory::bank[id-factory::first].name));
        CHECK(p.currentHead()==(id<numPresets?presetHead(id):id<factory::first?factory::v024::head(id-numPresets):factory::head(id-factory::first)));
    }
    std::cout<<"Set list editing, recall, scene bank, conflict and corruption checks passed\n";
}
