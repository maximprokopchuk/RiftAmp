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
    REQUIRE(p.getNumPrograms()==10);
    for(int i=0;i<rift::factory::size;i++){
        p.applyPreset(i,true);
        REQUIRE(p.currentHead()==rift::factory::head(i));
        auto data=p.patch("Take "+String(i));
        REQUIRE(rift::Library::save(file,data));
        p.setCurrentProgram(1);
        auto loaded=rift::Library::parse(file);
        REQUIRE(p.recall(loaded));
        REQUIRE(p.currentHead()==rift::factory::head(i)&&p.patchName()=="Take "+String(i));
        for(int k=0;k<rift::count;++k)REQUIRE(std::abs(p.read(k)-rift::factory::tone(i)[k])<.006f);
    }
    for(int i=0;i<5;i++){
        auto legacy=p.patch("Old five-way selector");
        legacy.getDynamicObject()->removeProperty("ampChoices");
        legacy["values"].getDynamicObject()->setProperty("ampModel",i/4.);
        REQUIRE(p.recall(legacy)&&p.currentHead()==i);
        REQUIRE(rift::Library::modelIndex(legacy)==i);
        legacy.getDynamicObject()->setProperty("ampChoices",8);
        REQUIRE(!p.recall(legacy));
    }
    auto corrupt=p.patch("Corrupt");corrupt["values"].getDynamicObject()->setProperty("gain",4.0);
    REQUIRE(!p.recall(corrupt)&&!p.recall(var()));
    REQUIRE(file.replaceWithText("{broken")&&rift::Library::parse(file).isVoid());
    p.setCurrentProgram(8);
    Component container;rift::LibraryView lib(p,root);container.addAndMakeVisible(lib);
    auto* list=dynamic_cast<ListBox*>(lib.findChildWithID("tones"));
    auto* search=dynamic_cast<TextEditor*>(lib.findChildWithID("search"));
    REQUIRE(list&&search);
    for(int width:{720,990,1536}){
        lib.setSize(width,roundToInt(width*1192./1536.));lib.open();
        REQUIRE(list->getModel()->getNumRows()==10);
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
    REQUIRE(list->getModel()->getNumRows()==1);
    auto* save=dynamic_cast<TextButton*>(lib.findChildWithID("Save"));
    auto* copy=dynamic_cast<TextButton*>(lib.findChildWithID("Save as"));
    auto* name=dynamic_cast<TextEditor*>(lib.findChildWithID("toneName"));
    auto* users=dynamic_cast<TextButton*>(lib.findChildWithID("My tones"));
    auto* done=dynamic_cast<TextButton*>(lib.findChildWithID("Done"));
    REQUIRE(save&&copy&&name&&users&&done&&!save->isEnabled());
    auto rename=[&](String text){name->setText(text,false);name->onTextChange();};
    rename("Duplicate name");copy->onClick();
    REQUIRE(list->getModel()->getNumRows()==1&&save->isEnabled()&&p.library.custom);
    auto original=p.library.source.file;
    auto firstText=original.loadFileAsString();
    p.write(rift::gain,1.1f,true);copy->onClick();
    auto second=p.library.source.file;
    REQUIRE(list->getModel()->getNumRows()==2&&original!=second&&original.loadFileAsString()==firstText);
    auto previous=second.loadFileAsString();
    p.write(rift::gain,2.3f,true);save->onClick();
    REQUIRE(second.loadFileAsString()!=previous&&original.loadFileAsString()==firstText);
    REQUIRE(list->getModel()->getNumRows()==2);
    rename("Another name");REQUIRE(!save->isEnabled());
    rename("Duplicate name");REQUIRE(save->isEnabled());
    done->onClick();lib.open();REQUIRE(save->isEnabled());
    int selected=list->getSelectedRow();REQUIRE(selected>=0);
    p.write(rift::gain,8.f,true);REQUIRE(p.saveScene(0,"Intro"));
    list->getModel()->returnKeyPressed(1-selected);
    REQUIRE(!p.hasScene(0)&&p.library.source.file==original);
    REQUIRE(lib.keyPressed(KeyPress(KeyPress::escapeKey)));
    REQUIRE(p.hasScene(0)&&p.library.source.file==second&&std::abs(p.read(rift::gain)-8.f)<.01f);
    lib.open();REQUIRE(save->isEnabled());
    list->getModel()->returnKeyPressed(1-list->getSelectedRow());
    REQUIRE(!p.hasScene(0));
    factory->onClick();list->getModel()->returnKeyPressed(1);
    REQUIRE(p.hasScene(0)&&p.getCurrentProgram()==1);
    REQUIRE(lib.keyPressed(KeyPress(KeyPress::escapeKey))&&p.library.source.file==second&&p.hasScene(0));
    lib.open();REQUIRE(save->isEnabled());
    REQUIRE(second.replaceWithText(firstText));
    save->onClick();REQUIRE(!save->isEnabled()&&second.loadFileAsString()==firstText);
    // After an external program change, even a stale button callback is harmless.
    factory->onClick();list->getModel()->returnKeyPressed(7);REQUIRE(!save->isEnabled());
    users->onClick();list->getModel()->returnKeyPressed(0);REQUIRE(save->isEnabled());
    p.setCurrentProgram(6);save->onClick();
    REQUIRE(!save->isEnabled()&&lib.keyPressed(KeyPress(KeyPress::escapeKey))&&p.getCurrentProgram()==6);
    REQUIRE(second.loadFileAsString()==firstText&&original.loadFileAsString()==firstText);
    lib.open();REQUIRE(!save->isEnabled());
    auto* audition=dynamic_cast<TextButton*>(lib.findChildWithID("Preview"));
    auto* cancel=dynamic_cast<TextButton*>(lib.findChildWithID("Cancel"));
    auto* savePage=dynamic_cast<TextButton*>(lib.findChildWithID("Save preset"));
    REQUIRE(audition&&cancel&&savePage);
    rift::PedalBoard rack;
    REQUIRE(rack.add(rift::Pedal::Digital,true)&&rack.add(rift::Pedal::Flanger,true)&&p.pedals.set(rack));
    rift::ParallelState secondPath;secondPath.on=true;
    REQUIRE(p.parallel.configure(secondPath));
    rift::Route advanced;advanced.advanced=true;p.changeRoute(advanced);
    auto graph=p.flowSnapshot();
    REQUIRE(graph.hasSplit()&&p.applyFlow(graph));
    lib.auditionFactory(0);
    REQUIRE(!p.matrix.active()&&p.pedals.board().count==0&&!p.parallel.enabled());
    cancel->onClick();
    REQUIRE(p.matrix.active()&&p.parallel.enabled()&&p.route().advanced&&p.pedals.board().count==2);
    REQUIRE(p.flowSnapshot().find(rift::FlowNode::PedalFX,1)>=0);
    lib.auditionFactory(-1);
    REQUIRE(p.getCurrentProgram()==9&&done->isEnabled()&&list->getSelectedRow()==9);
    cancel->onClick();REQUIRE(!lib.isVisible()&&p.getCurrentProgram()==6);
    lib.auditionFactory(10);
    REQUIRE(p.getCurrentProgram()==0&&done->isEnabled());done->onClick();
    REQUIRE(!lib.isVisible()&&p.getCurrentProgram()==0);
    lib.open();list->selectRow(2);audition->onClick();
    REQUIRE(p.getCurrentProgram()==2&&done->isEnabled());
    savePage->onClick();REQUIRE(name->isVisible()&&!list->isVisible());
    cancel->onClick();REQUIRE(lib.isVisible()&&list->isVisible()&&done->isEnabled());
    cancel->onClick();REQUIRE(!lib.isVisible()&&p.getCurrentProgram()==0);
    rift::uiChoice().store(true);lib.setSize(720,559);
    auto capture=[&](String title){
        auto image=lib.createComponentSnapshot(lib.getLocalBounds());
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/"+title+".png"));
        out.setPosition(0);out.truncate();return PNGImageFormat().writeImageToStream(image,out);
    };
    lib.auditionFactory(3);REQUIRE(capture("library-ru-720"));cancel->onClick();
    lib.openSave();REQUIRE(name->isVisible()&&!list->isVisible()&&!save->isEnabled());
    REQUIRE(capture("save-ru-720"));
    rename("Live presets");copy->onClick();
    REQUIRE(!lib.isVisible()&&p.patchName()=="Live presets"&&p.library.source.file.existsAsFile());
    lib.openSave();REQUIRE(save->isEnabled());
    p.setCurrentProgram(3);copy->onClick();REQUIRE(lib.isVisible()&&!p.library.custom);
    cancel->onClick();rift::uiChoice().store(false);
    std::cout<<"10 patches across five heads, safe import, user bank, Save as, preview rollback, filters, three layouts OK\n";
}
