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
    TextButton cancel{"Cancel"},audition{"Preview"},savePage{"Save preset"};
    bool saving=false,direct=false;
    unsigned saveGeneration=0;
    String previewKey;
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
    bool previewing()const{
        return !originalTone.isVoid()&&previewGeneration==proc.library.generation.load();
    }
    void updateSave(){
        bool validName=name.getText().trim().isNotEmpty();
        save.setEnabled(hasSource()&&validName&&name.getText().trim()==proc.patchName());
        saveAs.setEnabled(validName);
        repaint();
    }
    void updateActions(){
        audition.setEnabled(isPositiveAndBelow(list.getSelectedRow(),getNumRows()));
        done.setEnabled(previewing()&&(!audition.isEnabled()||shown[size_t(list.getSelectedRow())].key==previewKey));
        cancel.setButtonText(saving&&!direct?uiText("Back","Назад"):uiText("Cancel","Отмена"));
    }
    void page(bool edit){
        saving=edit;
        for(Component* child:std::array<Component*,10>{&query,&factory,&user,&liked,&amp,&list,&importFile,&audition,&done,&savePage})child->setVisible(!saving);
        for(Component* child:std::array<Component*,3>{&name,&save,&saveAs})child->setVisible(saving);
        if(saving)saveGeneration=proc.library.generation.load();else list.setVisible(getNumRows()>0);
        notice.clear();resized();updateActions();updateSave();
        if(isShowing()){
            if(saving){name.grabKeyboardFocus();name.selectAll();}
            else if(list.isShowing())list.grabKeyboardFocus();else query.grabKeyboardFocus();
        }
    }
    void back(){
        if(saving&&!direct)page(false);
        else close(true);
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
        originalTone=var{};originalSource={};previewKey.clear();
        setVisible(false);
        if(auto* parent=getParentComponent())parent->repaint();
    }
    std::unique_ptr<FileChooser> chooser;
    Colour accent{0xffffa448};
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(jmin(saving?666:926,getWidth()-28),jmin(saving?322:680,getHeight()-26));}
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
        if(e.x>=38&&isPositiveAndBelow(i,getNumRows())&&previewing()&&shown[size_t(i)].key==previewKey)close();
    }
    void selectedRowsChanged(int)override{updateActions();}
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
        list.selectRow(i);
        auto& lib=proc.library;
        const bool start=originalTone.isVoid()||previewGeneration!=lib.generation.load();
        const auto before=start?proc.patch(proc.patchName()):var{};
        const auto source=start&&hasSource()?lib.source:Library::SourceFile{};
        if(e.id>=0){
            // A factory tone keeps the player's scene bank, never a bank
            // belonging to a user tone that was only being auditioned.
            if(!start&&previewKey.endsWithIgnoreCase(".rift"))proc.scenes.replace(originalTone);
            proc.applyPreset(e.id,true);
        }
        else{
            const auto text=Library::readText(e.file);
            if(!proc.recall(JSON::parse(text))){
                report(uiText("Cannot load this .rift. Check the format and 64 KB limit.","Не удалось загрузить .rift. Проверь формат и размер до 64 КБ."));return;
            }
            lib.source={e.file,text,lib.generation.load()};
        }
        if(start){originalTone=before;originalSource=source;}
        previewGeneration=lib.generation.load();previewKey=e.key;updateActions();
        name.setText(proc.patchName(),false);updateSave();
        notice.clear();
        repaint();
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
            if(find.isNotEmpty()){
                auto terms=e.name+" "+e.genre+" "+headNames[e.head];
                if(e.id>=0)terms+=" "+String(factory::bank[e.id].genre)+" "+String::fromUTF8(factory::bank[e.id].genreRu);
                if(!terms.containsIgnoreCase(find))continue;
            }
            shown.push_back(e);
        }
        factory.setToggleState(group==0,dontSendNotification);
        user.setToggleState(group==1,dontSendNotification);
        liked.setToggleState(group==2,dontSendNotification);
        list.deselectAllRows();list.updateContent();list.scrollToEnsureRowIsOnscreen(0);
        for(int i=0;i<getNumRows();i++){
            auto& e=shown[size_t(i)];
            if(proc.library.custom?(hasSource()&&e.file==proc.library.source.file):!proc.archivedProgram()&&e.id==proc.getCurrentProgram()){
                list.selectRow(i);break;
            }
        }
        list.setVisible(!saving&&getNumRows()>0);updateActions();list.repaint();repaint();
    }
    void scan(){
        all.clear();stars.clear();
        auto f=root.getChildFile("favourites.txt");
        if(f.getSize()<131072)f.readLines(stars);
        for(int i=0;i<factory::size;++i){
            const auto& item=factory::bank[i];
            all.push_back({i,"F"+String(factory::first+i),item.name,uiText(item.genre,item.genreRu),factory::head(i),{}});
        }
        auto files=root.findChildFiles(File::findFiles,false,"*.rift");
        for(auto& file:files){
            auto data=Library::parse(file);
            if(data.isVoid()||!Scenes::valid(data))continue;
            int head=Library::modelIndex(data);
            all.push_back({-1,file.getFileName(),data["name"].toString(),uiText("User","Свой"),jlimit(0,headCount-1,head),file});
        }
        filter();
    }
    void storeTone(const var& data,bool replace,bool imported=false){
        if(!imported&&saving&&saveGeneration!=proc.library.generation.load()){
            report(uiText("The tone changed. Reopen Save preset.","Звук изменился. Открой сохранение ещё раз."));return;
        }
        if(!Library::valid(data)||!Scenes::valid(data)){
            report(uiText("Check the name or choose a valid .rift file up to 64 KB.","Проверь имя или выбери исправный файл .rift до 64 КБ."));return;
        }
        auto& lib=proc.library;
        if(replace&&(!hasSource()||name.getText().trim()!=proc.patchName()||
                     lib.source.file.isSymbolicLink()||Library::readText(lib.source.file)!=lib.source.original)){
            save.setEnabled(false);
            report(uiText("Preset changed or missing. Use Save copy.","Пресет изменён или удалён. Нажми «Сохранить копию»."));return;
        }
        const auto file=replace?lib.source.file:root.getChildFile(Uuid().toString()+".rift");
        if(!Library::save(file,data)){report(uiText("Could not save this preset.","Не удалось сохранить пресет."));return;}
        if(!imported){
            originalTone=var{};originalSource={};previewKey.clear();
            lib.userName=data["name"].toString();lib.custom=true;
            lib.source={file,Library::readText(file),lib.generation.load()};
            name.setText(lib.userName,false);updateSave();
            if(auto* parent=getParentComponent())parent->repaint();
        }
        if(!imported&&saving){
            if(direct){close();return;}
            page(false);
        }
        group=1;query.setText({},false);amp.setSelectedId(1,dontSendNotification);scan();
        report((imported?uiText("Imported","Импортировано"):uiText("Saved","Сохранено"))+"    /    "+data["name"].toString());
    }
    void fileDialog(bool writing){
        if(writing&&saving&&saveGeneration!=proc.library.generation.load()){
            report(uiText("The tone changed. Reopen Save preset.","Звук изменился. Открой сохранение ещё раз."));return;
        }
        auto data=writing?proc.patch(saving?name.getText():proc.patchName()):var{};
        if(writing&&!Library::valid(data)){report(uiText("Enter a name before exporting.","Введи имя для экспорта."));return;}
        chooser=std::make_unique<FileChooser>(writing?uiText("Export current tone","Экспортировать звук"):uiText("Import a RIFT tone","Импортировать пресет RIFT"),File(),"*.rift");
        Component::SafePointer<LibraryView> safe(this);
        chooser->launchAsync(FileBrowserComponent::canSelectFiles|(writing?
            FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode),
            [safe,data,writing](const FileChooser& c){
                auto f=c.getResult();
                if(!safe||f==File{})return;
                if(!writing){safe->storeTone(Library::parse(f),false,true);return;}
                auto out=f.withFileExtension("rift");
                if(out!=f&&out.exists()){safe->report(uiText("That file exists. Select the .rift file explicitly.","Файл уже есть. Выбери его с расширением .rift."));return;}
                safe->report(Library::save(out,data)?uiText("Exported   /   ","Экспортирован   /   ")+out.getFileName():uiText("Export failed.","Ошибка экспорта."));
            });
    }
public:
    explicit LibraryView(Processor& p,File directory=Library::directory()):proc(p),root(directory){
        setComponentID("library");setWantsKeyboardFocus(true);
        for(auto* b:{&factory,&user,&liked,&save,&saveAs,&importFile,&exportFile,&done,&audition,&cancel,&savePage}){
            b->setComponentID(b->getButtonText());b->setMouseCursor(MouseCursor::PointingHandCursor);addAndMakeVisible(b);
        }
        factory.onClick=[this]{group=0;filter();};user.onClick=[this]{group=1;filter();};
        liked.onClick=[this]{group=2;filter();};done.onClick=[this]{close();};
        cancel.onClick=[this]{back();};
        audition.onClick=[this]{choose(list.getSelectedRow(),false);};
        savePage.onClick=[this]{page(true);};
        query.onEscapeKey=name.onEscapeKey=[this]{back();};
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
        for(int i:catalogue)amp.addItem(headNames[i],i+2);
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
    void open(){begin(false);}
    void openSave(){begin(true);}
    void auditionFactory(int index){
        begin(false);
        group=0;filter();
        choose((index%factory::size+factory::size)%factory::size,false);
    }
private:
    void begin(bool saveOnly){
        direct=saveOnly;
        query.setTextToShowWhenEmpty(uiText("Search by name, genre or amp","Название, жанр или усилитель"),Colours::grey);
        name.setTextToShowWhenEmpty(uiText("Name this sound","Имя пресета"),Colours::grey);
        factory.setButtonText(uiText("Factory","Заводские"));
        user.setButtonText(uiText("My tones","Мои"));
        liked.setButtonText(uiText("Favourites","Избранное"));
        done.setButtonText(uiText("Apply","Применить"));
        audition.setButtonText(uiText("Preview","Слушать"));
        savePage.setButtonText(uiText("Save preset…","Сохранить…"));
        amp.changeItemText(1,uiText("All amps","Все усилители"));
        save.setButtonText(uiText("Update preset","Обновить пресет"));
        saveAs.setButtonText(uiText("Save copy","Сохранить копию"));
        originalTone=var{};originalSource={};previewKey.clear();
        importFile.setButtonText(uiText("Import","Импорт"));
        exportFile.setButtonText(uiText("Export","Экспорт"));

        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
        accent=proc.palette().accent;
        for(auto* b:{&factory,&user,&liked,&save,&saveAs,&importFile,&exportFile,&done,&audition,&cancel,&savePage}){
            b->setColour(TextButton::buttonColourId,(b==&saveAs||b==&done)?accent:proc.palette().tint(0xff363433));
            b->setColour(TextButton::buttonOnColourId,accent);
            b->setColour(TextButton::textColourOffId,(b==&saveAs||b==&done)?Colours::black:Colours::white);
            b->setColour(TextButton::textColourOnId,Colours::black);
        }
        name.setText(proc.patchName(),false);query.setText({},false);
        amp.setSelectedId(1,dontSendNotification);group=proc.library.custom?1:0;
        page(saveOnly);
        if(!saveOnly){scan();if(list.isShowing())list.grabKeyboardFocus();}
    }
public:
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        back();return true;
    }
    void resized()override{
        auto b=card().reduced(22);
        auto row=b.removeFromTop(36);
        if(saving){
            exportFile.setBounds(row.removeFromRight(110));
            b.removeFromTop(36);name.setBounds(b.removeFromTop(40));
            auto bottom=b.removeFromBottom(42);
            cancel.setBounds(bottom.removeFromLeft(106));
            saveAs.setBounds(bottom.removeFromRight(182));bottom.removeFromRight(10);
            save.setBounds(bottom.removeFromRight(174));return;
        }
        savePage.setBounds(row.removeFromRight(132));row.removeFromRight(8);
        exportFile.setBounds(row.removeFromRight(96));row.removeFromRight(8);
        importFile.setBounds(row.removeFromRight(96));
        b.removeFromTop(14);row=b.removeFromTop(36);
        factory.setBounds(row.removeFromLeft(97));row.removeFromLeft(5);
        user.setBounds(row.removeFromLeft(72));row.removeFromLeft(5);
        liked.setBounds(row.removeFromLeft(104));row.removeFromLeft(10);
        amp.setBounds(row.removeFromRight(128));row.removeFromRight(8);query.setBounds(row);
        b.removeFromTop(34);
        row=b.removeFromBottom(40);
        done.setBounds(row.removeFromRight(126));row.removeFromRight(8);
        cancel.setBounds(row.removeFromRight(94));row.removeFromRight(8);
        audition.setBounds(row.removeFromRight(102));b.removeFromBottom(48);
        list.setBounds(b);
    }
    void paint(Graphics& g)override{
        auto b=card();
        auto theme=proc.palette();
        g.fillAll(Colour(0xce000000));g.setColour(theme.tint(0xff212122));g.fillRoundedRectangle(b.toFloat(),14);
        auto label=[&](String s,int x,int y,int w,int h,float size,Colour ink,int style=Font::plain){
            g.setColour(ink);g.setFont(FontOptions(size,style));g.drawFittedText(s,x,y,w,h,Justification::centredLeft,1,.77f);
        };
        auto fg=theme.text,muted=theme.tint(0xffc5bdb4);
        int x=b.getX()+22,w=b.getWidth()-44,y=b.getY()+22;
        label(saving?uiText("SAVE PRESET","СОХРАНИТЬ ПРЕСЕТ"):uiText("PRESET LIBRARY","ПРЕСЕТЫ"),x,y,282,36,21,accent,Font::bold);
        if(saving){
            label(uiText("PRESET NAME","ИМЯ ПРЕСЕТА"),x,y+40,w,28,13,muted,Font::bold);
            label(hasSource()?uiText("Update replaces the original. Save copy creates a new file.",
                                     "Обновление заменит исходный пресет. Копия создаст новый файл."):
                              uiText("Save a new copy. Only a loaded user preset can be updated.",
                                     "Создай копию. Обновить можно только загруженный пользовательский пресет."),
                  x,y+122,w,28,15,fg);
            label(uiText("Includes the tone and scenes. NAM and IR files stay in the session.",
                         "Сохраняются звук и сцены. Файлы NAM и IR остаются в текущей сессии."),x,y+150,w,28,15,muted);
            auto hint=notice;
            if(hint.isEmpty()&&previewing())hint=uiText("Saving keeps the previewed sound and scenes.",
                                                         "Сохранение оставит прослушиваемый звук и его сцены.");
            label(hint,x,y+184,w,32,15,accent);return;
        }
        y=list.getY()-29;
        label(String(getNumRows())+uiText("   TONES","   ЗВУКОВ"),x+44,y,132,27,13,muted,Font::bold);
        label(uiText("STYLE","СТИЛЬ"),x+w-302,y,130,27,13,muted,Font::bold);
        label(uiText("AMP","УСИЛИТЕЛЬ"),x+w-153,y,120,27,13,muted,Font::bold);
        if(!getNumRows()){
            auto empty=group==2?uiText("Use the star beside a preset to add it here.","Нажми звезду рядом с пресетом для добавления в избранное."):
                                 uiText("No matches. Change the filters or import a .rift file up to 64 KB.",
                                        "Нет совпадений. Смени фильтр или импортируй .rift до 64 КБ.");
            label(empty,x+20,list.getBounds().getCentreY()-20,w-40,40,16,muted);
        }
        auto info=notice;
        if(info.isEmpty()){
            if(!previewing())info=uiText("Click to preview. Double-click to apply. Esc cancels the preview.",
                                         "Нажми для прослушивания. Двойной щелчок применит пресет. Esc отменит выбор.");
            else{
                if(proc.rig.setup().nam)info=uiText("NAM is active. ","NAM активен. ");
                if(previewKey.endsWithIgnoreCase(".rift"))
                    info+=uiText("Applying replaces all four scenes. Esc restores them.",
                                 "Применение заменит все четыре сцены. Esc вернёт их.");
                else info+=uiText("Apply keeps this sound. Esc restores the previous tone.",
                                  "«Применить» оставит этот звук. Esc вернёт прежний.");
            }
        }
        label(info,x,list.getBottom()+5,w,36,15,notice.isEmpty()&&!previewing()?muted:accent);
        label(previewing()?uiText("PREVIEW","ПРОСЛУШИВАНИЕ"):uiText("CURRENT TONE","ТЕКУЩИЙ ЗВУК"),
              x,done.getY()-2,w-356,19,12,muted,Font::bold);
        label(proc.patchName(),x,done.getY()+17,w-356,26,17,fg,Font::bold);
    }
};
}
