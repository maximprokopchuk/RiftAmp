#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Scene failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto first=std::make_unique<Processor>(),second=std::make_unique<Processor>();
    auto& p=*first;auto& q=*second;
    CHECK(!p.hasScene(-1)&&!p.recallScene(0)&&!p.saveScene(4,"missing"));
    const char* names[]={"Intro  /  Clean","Verse  /  Caldera","Breakdown  /  Forge","Solo  /  Lead"};
    int patches[]={1,6,7,8};
    for(int i=0;i<4;i++){p.setCurrentProgram(patches[i]);CHECK(p.saveScene(i,names[i]));}
    *p.bpm=177;
    auto bank=JSON::parse(JSON::toString(p.patch("Set 01")));
    CHECK(q.recall(bank)&&q.activeScene()==3);
    for(int i=0;i<4;i++){CHECK(q.recallScene(i)&&q.getCurrentProgram()==patches[i]&&q.patchName()==names[i]);}
    CHECK(q.bpm->get()==120);CHECK(p.recallScene(1));
    MemoryBlock state;p.getStateInformation(state);q.clearScene(2);
    q.setStateInformation(state.getData(),int(state.getSize()));
    CHECK(q.activeScene()==1&&q.hasScene(2)&&q.bpm->get()==177);
    CHECK(q.recallScene(2)&&q.getCurrentProgram()==7);
    CHECK(!q.legacyTone()&&q.currentHead()==int(Head::Forge));
    q.setStateInformation(state.getData(),int(state.getSize())-3);
    CHECK(q.hasScene(1)&&!q.modernLead.load()); // incomplete voice footer
    q.setStateInformation(state.getData(),int(state.getSize())-5);
    CHECK(q.hasScene(1)&&!q.modernLead.load()); // complete 0.18 scene bank
    q.setStateInformation(state.getData(),int(state.getSize())-8);CHECK(!q.hasScene(1));
    auto bad=bank.clone();bad.getDynamicObject()->setProperty("activeScene",9);CHECK(!p.recall(bad));
    CHECK(p.hasScene(1)&&p.hasScene(2));
    SceneView view(p);
    for(auto id:{"swap","match","resetMatch"})CHECK(!view.findChildWithID(id));
    auto* take=dynamic_cast<TextButton*>(view.findChildWithID("scene2"));CHECK(take);
    take->onClick();CHECK(p.activeScene()==2&&p.getCurrentProgram()==7);
    for(int w:{720,990,1536}){
        view.setSize(w,roundToInt(w*1192./1536.));view.open();
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/scenes-"+String(w)+".png"));
        out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(image,out));
    }
    auto* clear=dynamic_cast<TextButton*>(view.findChildWithID("clear0"));CHECK(clear);
    clear->onClick();CHECK(p.hasScene(0));clear->onClick();CHECK(!p.hasScene(0));
    CHECK(q.recall(JSON::parse(JSON::toString(p.patch("Partial"))))&&!q.hasScene(0)&&q.hasScene(1));
    auto* label=dynamic_cast<TextEditor*>(view.findChildWithID("sceneLabel"));
    auto* toStage=dynamic_cast<TextButton*>(view.findChildWithID("liveStage"));
    auto* save=dynamic_cast<TextButton*>(view.findChildWithID("saveScenes"));
    auto* store=dynamic_cast<TextButton*>(view.findChildWithID("store2"));
    CHECK(label&&toStage&&save&&store);
    bool openedStage=false,openedSave=false;
    view.showStage=[&]{openedStage=true;};
    view.savePreset=[&]{openedSave=true;};
    label->setText("New solo",false);take->onClick();
    CHECK(label->getText()=="New solo");
    store->onClick();CHECK(p.scenes.read(2)["name"].toString()==names[2]);
    CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&view.isVisible());
    toStage->onClick();CHECK(!view.isVisible()&&openedStage);
    uiChoice().store(true);view.open();CHECK(label->getText()=="New solo");
    view.setSize(720,559);
    {
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/scenes-ru-720.png"));
        out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(image,out));
    }
    store->onClick();store->onClick();
    CHECK(p.scenes.read(2)["name"].toString()=="New solo"&&label->getText().isEmpty());
    save->onClick();CHECK(openedSave&&view.isVisible());uiChoice().store(false);
    std::cout<<"Four scenes, portable and session restore, recall and clear controls OK\n";
}
