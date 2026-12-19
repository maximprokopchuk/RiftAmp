#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Integration failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto first=std::make_unique<Processor>(),second=std::make_unique<Processor>();
    auto& p=*first;auto& q=*second;
    p.prepareToPlay(48000,64);
    auto r=p.route();r.advanced=true;p.changeRoute(r);
    auto eq=p.masterEq.snapshot();eq.enabled=true;eq.bands[0].gain=-5;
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
    auto old=p.patch("Legacy",false);old.getDynamicObject()->removeProperty("masterEq");
    for(auto* par:p.powerStage.studio.values)old["values"].getDynamicObject()->removeProperty(par->getParameterID());
    CHECK(q.recall(old)&&!q.masterEq.snapshot().enabled&&q.powerStage.snapshot().studio.iron==0);
    std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
    auto& view=*editor;
    auto* launch=dynamic_cast<Button*>(view.findChildWithID("Tools"));CHECK(launch);
    auto* tools=view.findChildWithID("toolsView");CHECK(tools);
    const char* ids[]={"","pedals","powerView","powerView","parallelView","drumEditor","library","",
                       "sceneBank","diagnostics","stage","graphView","masterEq","drumEditor","powerView","powerView","rigView"};
    for(int width:{720,990,1536}){
        view.setSize(width,roundToInt(width*1192./1536.));
        for(int i=1;i<=16;++i){
            if(i==7)continue;
            launch->onClick();CHECK(tools->isVisible());
            if(i==1){
                auto image=view.createComponentSnapshot(view.getLocalBounds());
                FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/tools-"+String(width)+".png"));
                out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(image,out));
            }
            auto* tile=dynamic_cast<Button*>(tools->findChildWithID("tool"+String(i)));
            CHECK(tile&&tile->isEnabled()&&tools->getLocalBounds().contains(tile->getBounds()));
            tile->onClick();auto* panel=view.findChildWithID(ids[i]);
            CHECK(!tools->isVisible()&&panel&&panel->isVisible());
            if(i==16)CHECK(panel->findChildWithID("namLibrary")->isVisible());
            if(i==13)CHECK(panel->findChildWithID("drumSong")->isVisible());
            panel->setVisible(false);
        }
    }
    std::cout<<"Tools, all 15 destinations and combined preset compatibility OK\n";
}
