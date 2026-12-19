#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Scene failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto first=std::make_unique<Processor>(),second=std::make_unique<Processor>();
    auto& p=*first;auto& q=*second;
    CHECK(!p.hasScene(-1)&&!p.recallScene(0)&&!p.saveScene(4,"missing"));
    const char* names[]={"Intro  /  Glass","Verse  /  Piston","Breakdown  /  Forge","Solo  /  Velocity"};
    int patches[]={11,25,26,28};
    for(int i=0;i<4;i++){p.setCurrentProgram(patches[i]);CHECK(p.saveScene(i,names[i]));}
    *p.bpm=177;
    auto bank=JSON::parse(JSON::toString(p.patch("Set 01")));
    CHECK(q.recall(bank)&&q.activeScene()==3);
    for(int i=0;i<4;i++){CHECK(q.recallScene(i)&&q.getCurrentProgram()==patches[i]&&q.patchName()==names[i]);}
    CHECK(q.bpm->get()==120);CHECK(p.recallScene(1));
    MemoryBlock state;p.getStateInformation(state);q.clearScene(2);
    q.setStateInformation(state.getData(),int(state.getSize()));
    CHECK(q.activeScene()==1&&q.hasScene(2)&&q.bpm->get()==177);
    CHECK(q.recallScene(2)&&q.getCurrentProgram()==26);
    CHECK(q.modernLead->get());
    q.setStateInformation(state.getData(),int(state.getSize())-3);
    CHECK(q.hasScene(1)&&!q.modernLead->get()); // incomplete voice footer
    q.setStateInformation(state.getData(),int(state.getSize())-5);
    CHECK(q.hasScene(1)&&!q.modernLead->get()); // complete 0.18 scene bank
    q.setStateInformation(state.getData(),int(state.getSize())-8);CHECK(!q.hasScene(1));
    auto bad=bank.clone();bad.getDynamicObject()->setProperty("activeScene",9);CHECK(!p.recall(bad));
    CHECK(p.hasScene(1));p.compare();p.clearScene(2);p.compare();CHECK(p.hasScene(2));
    p.compare();CHECK(!p.hasScene(2));p.compare();
    auto& level=p.compareLevels;
    level.prepare(48000);
    auto play=[&](float v,int frames){std::vector<float> x(frames,v);level.process(x.data(),nullptr,frames,true);return x.back();};
    CHECK(play(.3f,960)==.3f);level.arm(true);
    CHECK(play(.1f,48000)==.1f);p.compare();CHECK(std::abs(play(.2f,48000)-.1f)<.0001f);
    CHECK(std::abs(level.trim()+6.02f)<.02f&&play(0,48000)==0);
    p.compare();CHECK(std::abs(play(.1f,48000)-.1f)<.001f);
    SceneView view(p);
    for(int w:{720,990,1536}){
        view.setSize(w,roundToInt(w*1192./1536.));view.open();
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/scenes-"+String(w)+".png"));
        out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(image,out));
    }
    auto* clear=dynamic_cast<TextButton*>(view.findChildWithID("clear0"));CHECK(clear);
    clear->onClick();CHECK(p.hasScene(0));clear->onClick();CHECK(!p.hasScene(0));
    CHECK(q.recall(JSON::parse(JSON::toString(p.patch("Partial"))))&&!q.hasScene(0)&&q.hasScene(1));
    std::cout<<"Four scenes, portable and session restore, A/B gain and controls OK\n";
}
