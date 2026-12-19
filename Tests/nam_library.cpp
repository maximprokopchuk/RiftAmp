#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"NAM library failure "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto first=std::make_unique<Processor>();auto& p=*first;
    p.prepareToPlay(48000,64);
    auto dir=File::getSpecialLocation(File::tempDirectory).getNonexistentChildFile("rift-captures","",true);
    struct Cleanup{File folder;~Cleanup(){folder.deleteRecursively();}} cleanup{dir};
    auto index=dir.getChildFile("captures.json");
    auto folder=dir.getChildFile("Test captures");
    CHECK(folder.createDirectory().wasOk());
    for(auto name:{"01   Clean glass","02   Modern rhythm","03   Lead boost","04   Red channel","05   Low gain","06   Unreadable"}){
        auto f=folder.getChildFile(String(name)+".nam");
        CHECK(f.replaceWithText(name[1]=='6'?"invalid":R"({"version":"0.5.4","architecture":"Linear","sample_rate":48000,"config":{"receptive_field":1,"bias":false},"weights":[0.5]})"));
    }
    NamLibrary shelf(p,index);shelf.setSize(990,768);shelf.open(Colour(0xffffad57));
    shelf.include({folder,folder});CHECK(shelf.count()==6&&!shelf.compare(0));
    shelf.edit(1,false);shelf.edit(3,false);
    CHECK(shelf.load(1)&&shelf.capture(0)&&shelf.load(3)&&shelf.capture(1));
    CHECK(shelf.compare(0)&&p.rig.setup().files[2].name.contains("Modern"));
    CHECK(shelf.compare(1)&&p.rig.setup().files[2].name.contains("Red"));
    auto image=shelf.createComponentSnapshot(shelf.getLocalBounds());
    FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/captures.png"));
    out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(image,out));
    CHECK(!shelf.load(5)&&p.rig.setup().files[2].name.contains("Red"));
    auto s=p.rig.setup();s.files[2].online=true;
    CHECK(p.configureRig(s)&&shelf.capture(0));shelf.clearOnline();CHECK(!shelf.compare(0)&&shelf.compare(1));
    NamLibrary other(p,index);other.open(Colours::orange);CHECK(!other.compare(1));
    auto* star=dynamic_cast<TextButton*>(other.findChildWithID("starredNAM"));CHECK(star);
    star->setToggleState(true,dontSendNotification);star->onClick();CHECK(other.count()==2);
    auto* query=dynamic_cast<TextEditor*>(other.findChildWithID("findNAM"));CHECK(query);
    query->setText("moderN",false);query->onTextChange();CHECK(other.count()==1);
    other.edit(0,true);CHECK(!other.count()&&folder.getNumberOfChildFiles(File::findFiles)==6);
    CHECK(!index.loadFileAsString().contains("weights"));
    std::cout<<"NAM index, search, favorites, temporary comparison and invalid model fallback OK\n";
}
