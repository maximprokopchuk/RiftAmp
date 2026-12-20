#pragma once
#include "UiLanguage.h"
namespace rift {
class LibraryView final:public Component,private ListBoxModel {
    Processor& proc;
    struct Entry {
        int id; String key,name,genre;int head;File file;
    };
    File root;
    std::vector<Entry> all,shown;
    StringArray stars;
    TextEditor query,name;
    TextButton factory{"Factory"},user{"My tones"},liked{"Favourites"},done{"Done"},save{"Save"},saveAs{"Save as"},importFile{"Import"},exportFile{"Export"};
    ComboBox amp;
    ListBox list{"Preset list",this};
    int group=0;
    String notice;
    // Esc cancels an audition only while the same library session owns it.
    var originalTone;
    Library::SourceFile originalSource;
    unsigned previewGeneration=0;
    bool hasSource()const{
        const auto& lib=proc.library;
        return lib.custom&&lib.source.generation==lib.generation.load()&&
               lib.source.file.getParentDirectory()==root&&lib.source.original.isNotEmpty();
    }
    void updateSave(){
        save.setEnabled(hasSource()&&name.getText().trim()==proc.patchName());
    }
    void cancelPreview(){
        auto& lib=proc.library;
        if(!originalTone.isVoid()&&previewGeneration==lib.generation.load()&&proc.recall(originalTone,false)){
            lib.source=originalSource;
            if(lib.source.original.isNotEmpty())lib.source.generation=lib.generation.load();
        }
    }
    void close(bool cancel=false){
        if(cancel)cancelPreview();
        originalTone=var{};originalSource={};
        setVisible(false);
        if(auto* parent=getParentComponent())parent->repaint();
    }
    std::unique_ptr<FileChooser> chooser;
    Colour accent{0xffffa448};
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(jmin(850,getWidth()-28),jmin(620,getHeight()-26));}
    int getNumRows()override{return int(shown.size());}
    void paintListBoxItem(int i,Graphics& g,int w,int h,bool selected)override{
        if(!isPositiveAndBelow(i,getNumRows()))return;
        auto& e=shown[size_t(i)];
        if(selected)g.fillAll(accent.withAlpha(.12f));
        g.setColour(Colours::white.withAlpha(.07f));g.fillRect(0,h-1,w,1);
        auto text=[&](String s,int x,int width,Colour c,float size,bool bold=false){
            g.setColour(c);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
            g.drawFittedText(s,x,0,width,h,Justification::centredLeft,1,.85f);
        };
        bool fav=stars.contains(e.key);
        Path star;star.addStar({19.f,h*.5f},5,4.7f,9.5f);
        g.setColour(fav?accent:Colours::grey);
        if(fav)g.fillPath(star);else g.strokePath(star,PathStrokeType(1.25f));
        text(e.id<0?"U":String(e.id+1).paddedLeft('0',2),44,33,accent,13);
        text(e.name,82,w-379,selected?accent:Colours::white,16,true);
        text(e.genre,w-289,144,Colour(0xffc7c2bd),14);
        text(headNames[e.head],w-140,128,selected?accent:Colour(0xffe6d7c8),14,true);
    }
    void listBoxItemClicked(int i,const MouseEvent& e)override{choose(i,e.x<38);}
    void listBoxItemDoubleClicked(int i,const MouseEvent& e)override{
        if(e.x>=38&&isPositiveAndBelow(i,getNumRows())&&!originalTone.isVoid())close();
    }
    void returnKeyPressed(int i)override{choose(i,false);}
    void report(String s){notice=s;repaint();}
    void choose(int i,bool star){
        if(!isPositiveAndBelow(i,getNumRows()))return;
        auto e=shown[size_t(i)];
        if(star){
            auto next=stars;
            if(next.contains(e.key))next.removeString(e.key);else next.add(e.key);
            if(root.createDirectory().failed()||!root.getChildFile("favourites.txt").replaceWithText(next.joinIntoString("\n"))){
                report(uiText("Could not save favourites.","Не удалось сохранить избранное."));return;
            }
            stars=next;filter();return;
        }
        auto& lib=proc.library;
        const bool start=originalTone.isVoid()||previewGeneration!=lib.generation.load();
        const auto before=start?proc.patch(proc.patchName()):var{};
        const auto source=start&&hasSource()?lib.source:Library::SourceFile{};
        if(e.id>=0)proc.applyPreset(e.id,true);
        else{
            const auto text=Library::readText(e.file);
            if(!proc.recall(JSON::parse(text))){
                report(uiText("Cannot read this preset.","Не удалось прочитать пресет."));return;
            }
            lib.source={e.file,text,lib.generation.load()};
        }
        if(start){originalTone=before;originalSource=source;}
        previewGeneration=lib.generation.load();
        name.setText(proc.patchName(),false);updateSave();
        report(proc.rig.setup().nam?uiText("NAM is active. Turn it off to hear the amp.","Отключи NAM, чтобы услышать усилитель."):
               uiText("Preview    /    Done to keep, Esc to cancel","Прослушивание    /    Готово — оставить, Esc — отменить"));
        if(auto* parent=getParentComponent())parent->repaint();
    }
    void filter(){
        shown.clear();
        const auto find=query.getText().trim();
        for(auto& e:all){
            if(group==0&&e.id<0)continue;
            if(group==1&&e.id>=0)continue;
            if(group==2&&!stars.contains(e.key))continue;
            if(amp.getSelectedId()>1&&amp.getSelectedId()!=e.head+2)continue;
            if(find.isNotEmpty()&&!(e.name+" "+e.genre+" "+headNames[e.head]).containsIgnoreCase(find))continue;
            shown.push_back(e);
        }
        factory.setToggleState(group==0,dontSendNotification);
        user.setToggleState(group==1,dontSendNotification);
        liked.setToggleState(group==2,dontSendNotification);
        list.deselectAllRows();list.updateContent();list.scrollToEnsureRowIsOnscreen(0);
        for(int i=0;i<getNumRows();i++){
            auto& e=shown[size_t(i)];
            if(proc.library.custom?(hasSource()&&e.file==proc.library.source.file):e.id==proc.getCurrentProgram()){
                list.selectRow(i);break;
            }
        }
        list.repaint();repaint();
    }
    void scan(){
        all.clear();stars.clear();
        auto f=root.getChildFile("favourites.txt");
        if(f.getSize()<131072)f.readLines(stars);
        for(int i=0;i<numPresets;++i)all.push_back({i,"F"+String(i),presets[i],genres[i],presetHead(i),{}});
        auto files=root.findChildFiles(File::findFiles,false,"*.rift");
        for(auto& file:files){
            auto data=Library::parse(file);
            if(data.isVoid())continue;
            int head=Library::modelIndex(data);
            all.push_back({-1,file.getFileName(),data["name"].toString(),"User",jlimit(0,headCount-1,head),file});
        }
        filter();
    }
    void storeTone(const var& data,bool replace,bool imported=false){
        if(!Library::valid(data)){report(uiText("Enter a name or select a valid .rift file.","Введи имя или выбери исправный файл .rift."));return;}
        auto& lib=proc.library;
        if(replace&&(!hasSource()||name.getText().trim()!=proc.patchName()||
                     lib.source.file.isSymbolicLink()||Library::readText(lib.source.file)!=lib.source.original)){
            save.setEnabled(false);
            report(uiText("Preset changed or missing. Use Save as.","Пресет изменён или удалён. Нажми «Сохранить как»."));return;
        }
        const auto file=replace?lib.source.file:root.getChildFile(Uuid().toString()+".rift");
        if(!Library::save(file,data)){report(uiText("Could not save this preset.","Не удалось сохранить пресет."));return;}
        if(!imported){
            originalTone=var{};originalSource={};
            lib.userName=data["name"].toString();lib.custom=true;
            lib.source={file,Library::readText(file),lib.generation.load()};
            name.setText(lib.userName,false);updateSave();
            if(auto* parent=getParentComponent())parent->repaint();
        }
        group=1;query.setText({},false);amp.setSelectedId(1,dontSendNotification);scan();
        report((imported?uiText("Imported","Импортировано"):uiText("Saved","Сохранено"))+"    /    "+data["name"].toString());
    }
    void fileDialog(bool writing){
        auto data=writing?proc.patch(name.getText()):var{};
        if(writing&&!Library::valid(data)){report("Enter a name before exporting.");return;}
        chooser=std::make_unique<FileChooser>(writing?"Export current tone":"Import a RIFT tone",File(),"*.rift");
        Component::SafePointer<LibraryView> safe(this);
        chooser->launchAsync(FileBrowserComponent::canSelectFiles|(writing?
            FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode),
            [safe,data,writing](const FileChooser& c){
                auto f=c.getResult();
                if(!safe||f==File{})return;
                if(!writing){safe->storeTone(Library::parse(f),false,true);return;}
                auto out=f.withFileExtension("rift");
                if(out!=f&&out.exists()){safe->report("That file exists. Choose the .rift file explicitly.");return;}
                safe->report(Library::save(out,data)?"Exported   /   "+out.getFileName():"Export failed.");
            });
    }
public:
    explicit LibraryView(Processor& p,File directory=Library::directory()):proc(p),root(directory){
        setComponentID("library");setWantsKeyboardFocus(true);
        for(auto* b:{&factory,&user,&liked,&save,&saveAs,&importFile,&exportFile,&done}){
            b->setComponentID(b->getButtonText());addAndMakeVisible(b);
        }
        factory.onClick=[this]{group=0;filter();};user.onClick=[this]{group=1;filter();};
        liked.onClick=[this]{group=2;filter();};done.onClick=[this]{close();};
        query.setComponentID("search");name.setComponentID("toneName");
        for(auto* field:{&query,&name}){
            addAndMakeVisible(field);
            field->setIndents(10,9);field->setInputRestrictions(48);
            field->setColour(TextEditor::backgroundColourId,Colour(0xff151515));
            field->setColour(TextEditor::outlineColourId,Colour(0xff484542));
        }
        query.setTextToShowWhenEmpty("Search by name, genre or amp",Colours::grey);
        query.onTextChange=[this]{filter();};
        name.setTextToShowWhenEmpty("Name this sound",Colours::grey);
        amp.addItem(uiText("All amps","Все усилители"),1);
        for(int i=0;i<headCount;++i)amp.addItem(headNames[i],i+2);
        amp.setSelectedId(1,dontSendNotification);
        amp.onChange=[this]{filter();};addAndMakeVisible(amp);
        list.setRowHeight(39);list.setComponentID("tones");addAndMakeVisible(list);
        list.setColour(ListBox::backgroundColourId,Colour(0xff171718));
        name.onTextChange=[this]{updateSave();};
        save.onClick=[this]{storeTone(proc.patch(name.getText()),true);};
        saveAs.onClick=[this]{storeTone(proc.patch(name.getText()),false);};
        exportFile.onClick=[this]{fileDialog(true);};importFile.onClick=[this]{fileDialog(false);};
    }
    ~LibraryView()override{list.setModel(nullptr);}
    void open(){
        query.setTextToShowWhenEmpty(uiText("Search by name, genre or amp","Название, жанр или усилитель"),Colours::grey);
        name.setTextToShowWhenEmpty(uiText("Name this sound","Имя пресета"),Colours::grey);
        factory.setButtonText(uiText("Factory","Заводские"));
        user.setButtonText(uiText("My tones","Мои"));
        liked.setButtonText(uiText("Favourites","Избранное"));
        done.setButtonText(uiText("Done","Готово"));
        amp.changeItemText(1,uiText("All amps","Все усилители"));
        save.setButtonText(uiText("Save","Сохранить"));
        saveAs.setButtonText(uiText("Save as","Сохранить как"));
        originalTone=var{};originalSource={};
        importFile.setButtonText(uiText("Import","Импорт"));
        exportFile.setButtonText(uiText("Export","Экспорт"));

        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
        accent=proc.palette().accent;
        for(auto* b:{&factory,&user,&liked,&save,&saveAs,&importFile,&exportFile,&done}){
            b->setColour(TextButton::buttonColourId,b==&saveAs?accent:Colour(0xff363433));
            b->setColour(TextButton::buttonOnColourId,accent);
            b->setColour(TextButton::textColourOffId,b==&saveAs?Colours::black:Colours::white);
            b->setColour(TextButton::textColourOnId,Colours::black);
        }
        name.setText(proc.patchName(),false);updateSave();query.setText({},false);
        amp.setSelectedId(1,dontSendNotification);group=proc.library.custom?1:0;
        scan();report(uiText("Click a star to favourite. Click a row to listen. Double-click to return.","Звезда добавит в избранное. Щелчок для прослушивания, двойной щелчок для возврата."));
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        close(true);return true;
    }
    void resized()override{
        auto b=card().reduced(22);
        auto row=b.removeFromTop(34);
        done.setBounds(row.removeFromRight(81));
        b.removeFromTop(15);row=b.removeFromTop(36);
        factory.setBounds(row.removeFromLeft(83));row.removeFromLeft(5);
        user.setBounds(row.removeFromLeft(89));row.removeFromLeft(5);
        liked.setBounds(row.removeFromLeft(105));row.removeFromLeft(10);
        amp.setBounds(row.removeFromRight(123));row.removeFromRight(8);query.setBounds(row);
        b.removeFromTop(34);b.removeFromBottom(29);
        row=b.removeFromBottom(36);
        exportFile.setBounds(row.removeFromRight(86));row.removeFromRight(6);
        importFile.setBounds(row.removeFromRight(86));row.removeFromRight(18);
        saveAs.setBounds(row.removeFromRight(126));row.removeFromRight(7);
        save.setBounds(row.removeFromRight(99));row.removeFromRight(7);
        name.setBounds(row);b.removeFromBottom(43);list.setBounds(b);
    }
    void paint(Graphics& g)override{
        auto b=card();
        g.fillAll(Colour(0xbd000000));g.setColour(Colour(0xff212122));g.fillRoundedRectangle(b.toFloat(),14);
        int x=list.getX(),y=list.getY()-29,w=list.getWidth();
        g.setColour(accent);g.setFont(FontOptions(20,Font::bold));
        g.drawText(uiText("PRESET LIBRARY","ПРЕСЕТЫ"),x,b.getY()+21,210,35,Justification::centredLeft);
        g.setColour(Colour(0xffc5bdb4));g.setFont(FontOptions(14));
        g.drawText(notice,x,list.getBottom()+5,w,32,Justification::centredLeft);
        g.drawText(uiText("Save updates the current user preset. Save as creates a new copy.","«Сохранить» обновит текущий пресет. «Сохранить как» создаст копию."),x,b.getBottom()-45,w,25,Justification::centredLeft);
        g.setFont(FontOptions(12,Font::bold));
        g.drawText(String(getNumRows())+uiText("   TONES","   ЗВУКОВ"),x+44,y,132,27,Justification::centredLeft);
        g.drawText(uiText("STYLE","СТИЛЬ"),x+w-302,y,130,27,Justification::centredLeft);
        g.drawText(uiText("AMP","УСИЛИТЕЛЬ"),x+w-153,y,120,27,Justification::centredLeft);
    }
};
}
