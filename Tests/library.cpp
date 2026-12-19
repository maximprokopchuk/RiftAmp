#include "../Source/Rift.cpp"
#include <iostream>
using namespace juce;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"Library failed at line "<<__LINE__<<std::endl;return 2;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto owner=std::make_unique<rift::Processor>();
    auto& p=*owner;
    auto root=File::getCurrentWorkingDirectory().getChildFile("build-out/test-presets").getChildFile(Uuid().toString());
    auto file=root.getChildFile("example.rift");
    REQUIRE(p.getNumPrograms()==36);
    for(int i=0;i<36;i++){
        p.applyPreset(i,true);
        REQUIRE(p.ampModel->getIndex()==rift::presetHead(i));
        auto data=p.patch("Take "+String(i));
        REQUIRE(rift::Library::save(file,data));
        p.setCurrentProgram(1);
        auto loaded=rift::Library::parse(file);
        REQUIRE(p.recall(loaded));
        REQUIRE(p.ampModel->getIndex()==rift::presetHead(i)&&p.patchName()=="Take "+String(i));
        for(int k=0;k<rift::count;++k)REQUIRE(std::abs(p.read(k)-rift::preset(i)[k])<.006f);
    }
    for(int i=0;i<5;i++){
        auto legacy=p.patch("Old five-way selector");
        legacy.getDynamicObject()->removeProperty("ampChoices");
        legacy["values"].getDynamicObject()->setProperty("ampModel",i/4.);
        REQUIRE(p.recall(legacy)&&p.ampModel->getIndex()==i);
        REQUIRE(rift::Library::modelIndex(legacy)==i);
        legacy.getDynamicObject()->setProperty("ampChoices",7);
        REQUIRE(!p.recall(legacy));
    }
    auto corrupt=p.patch("Corrupt");corrupt["values"].getDynamicObject()->setProperty("gain",4.0);
    REQUIRE(!p.recall(corrupt)&&!p.recall(var()));
    REQUIRE(file.replaceWithText("{broken")&&rift::Library::parse(file).isVoid());
    p.setCurrentProgram(8);p.compare();
    p.setCurrentProgram(26);p.write(rift::gain,1.1f,true);p.compare();
    REQUIRE(p.getCurrentProgram()==8&&std::abs(p.read(rift::gain)-6.8f)<.01f);
    p.compare();REQUIRE(p.getCurrentProgram()==26&&std::abs(p.read(rift::gain)-1.1f)<.01f);
    Component container;rift::LibraryView lib(p,root);container.addAndMakeVisible(lib);
    auto* list=dynamic_cast<ListBox*>(lib.findChildWithID("tones"));
    auto* search=dynamic_cast<TextEditor*>(lib.findChildWithID("search"));
    REQUIRE(list&&search);
    for(int width:{720,990,1536}){
        lib.setSize(width,roundToInt(width*1192./1536.));lib.open();
        REQUIRE(list->getModel()->getNumRows()==36);
        auto shot=lib.createComponentSnapshot(lib.getLocalBounds());
        auto out=File::getCurrentWorkingDirectory().getChildFile("build-out/library"+String(width)+".png");
        FileOutputStream stream(out);stream.setPosition(0);stream.truncate();
        REQUIRE(PNGImageFormat().writeImageToStream(shot,stream));
    }
    auto* favourites=dynamic_cast<TextButton*>(lib.findChildWithID("Favourites"));
    auto* factory=dynamic_cast<TextButton*>(lib.findChildWithID("Factory"));
    auto now=Time::getCurrentTime();
    auto pt=Point<float>(15,10);
    auto star=MouseEvent(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys::leftButtonModifier,
                         1,0,0,0,0,list,list,now,pt,now,1,false);
    REQUIRE(favourites&&factory);
    list->getModel()->listBoxItemClicked(8,star);
    lib.open();favourites->onClick();REQUIRE(list->getModel()->getNumRows()==1);
    list->getModel()->returnKeyPressed(0);REQUIRE(p.getCurrentProgram()==8);
    list->getModel()->listBoxItemClicked(0,star);REQUIRE(list->getModel()->getNumRows()==0);
    factory->onClick();
    search->setText("Thrash",false);search->onTextChange();
    REQUIRE(list->getModel()->getNumRows()>=3);
    auto* save=dynamic_cast<TextButton*>(lib.findChildWithID("Save new"));
    REQUIRE(save);save->onClick();REQUIRE(list->getModel()->getNumRows()==1);
    std::cout<<"36 patches across six heads, safe import, user bank, A/B, filters, three layouts OK\n";
}
