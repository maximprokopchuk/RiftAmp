#pragma once
#include "ToneStatus.h"
namespace rift {
// Only paths chosen on this computer and stars are persistent. Audition slots
// stay in the editor. The rig validates the complete replacement before use.
class NamLibrary final:public Component, private ListBoxModel, private Timer {
    struct Entry { File file; bool star=false; };
    static constexpr int limit=512;
    Processor& proc;
    File index;
    std::vector<Entry> all,shown;
    RigFile slots[2];
    TextEditor query;
    ListBox list{"Local NAM files",this};
    TextButton add{"Add files"},folder{"Add folder"},stars{"Favorites"},browse{"TONE3000"},done{"Done"};
    TextButton hear{"Load selected"},remove{"Forget"},store[2],play[2];
    std::unique_ptr<FileChooser> picker;
    String status,current;
    Colour accent{0xffffa448};
    int stamp=-1;
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(696,530);}
    void readIndex(){
        all.clear();
        if(index.getSize()>2*1024*1024)return;
        auto data=JSON::parse(index.loadFileAsString());
        if(auto* rows=data.getArray())for(auto& row:*rows){
            auto path=row["path"].toString();
            if(File::isAbsolutePath(path)&&path.endsWithIgnoreCase(".nam")&&path.length()<=2048)
                all.push_back({File(path),bool(row["star"])});
            if(all.size()>=limit)break;
        }
    }
    void save(){
        Array<var> rows;
        for(auto& row:all){
            auto* item=new DynamicObject;
            item->setProperty("path",row.file.getFullPathName());item->setProperty("star",row.star);
            rows.add(var(item));
        }
        if(index.getParentDirectory().createDirectory().failed()||!index.replaceWithText(JSON::toString(rows,true)))
            status=uiText("Could not save your file list.","Не удалось сохранить список файлов.");
        refresh();
    }
    void refresh(){
        list.deselectAllRows();
        shown.clear();
        const auto text=query.getText().trim();
        for(auto& row:all)if((!stars.getToggleState()||row.star)&&
            (row.file.getFileName().containsIgnoreCase(text)||row.file.getParentDirectory().getFileName().containsIgnoreCase(text)))
            shown.push_back(row);
        std::stable_sort(shown.begin(),shown.end(),[](auto& a,auto& b){
            return a.file.getFileName().compareNatural(b.file.getFileName())<0;
        });
        list.updateContent();selectedRowsChanged(-1);repaint();
    }
    void pick(bool dir){
        picker=std::make_unique<FileChooser>(dir?uiText("Add a folder of NAM files","Добавить папку с моделями NAM"):uiText("Select NAM files","Выбрать файлы NAM"),File(),dir?"*":"*.nam");
        Component::SafePointer<NamLibrary> safe(this);
        auto flags=FileBrowserComponent::openMode|(dir?FileBrowserComponent::canSelectDirectories:
                   FileBrowserComponent::canSelectMultipleItems|FileBrowserComponent::canSelectFiles);
        picker->launchAsync(flags,[safe](const FileChooser& chooser){
            if(safe&&!chooser.getResults().isEmpty())safe->include(chooser.getResults());
        });
    }
    int getNumRows()override{return int(shown.size());}
    void paintListBoxItem(int i,Graphics& g,int w,int h,bool selected)override{
        if(!isPositiveAndBelow(i,getNumRows()))return;
        auto& row=shown[size_t(i)];
        g.fillAll(selected?accent.withAlpha(.2f):Colour(i%2?0xff1a1b1d:0xff202123));
        Path star;star.addStar({20.f,h*.5f},5,4.6f,10.f);
        g.setColour(row.star?accent:Colours::grey);
        if(row.star)g.fillPath(star);else g.strokePath(star,PathStrokeType(1.3f));
        g.setColour(Colours::white);g.setFont(FontOptions(16,Font::bold));
        g.drawText(row.file.getFileNameWithoutExtension(),44,0,w-252,h,Justification::centredLeft);
        g.setColour(Colour(0xffbbbfc5));g.setFont(FontOptions(15));
        g.drawText(row.file.getParentDirectory().getFileName(),w-204,0,190,h,Justification::centredRight);
    }
    void listBoxItemClicked(int i,const MouseEvent& e)override{if(e.x<40)edit(i,false);}
    void listBoxItemDoubleClicked(int i,const MouseEvent& e)override{if(e.x>=40)load(i);}
    void returnKeyPressed(int i)override{load(i);}
    void selectedRowsChanged(int i)override{hear.setEnabled(i>=0);remove.setEnabled(i>=0);}
    void timerCallback()override{
        if(proc.rig.revision.load()==stamp)return;
        stamp=proc.rig.revision.load();auto setup=proc.rig.setup();
        current=setup.nam?setup.files[2].name:String();
        for(int i=0;i<2;++i){
            store[i].setEnabled(current.isNotEmpty());play[i].setEnabled(!slots[i].bytes.isEmpty());
            play[i].setToggleState(setup.nam&&slots[i].name==current&&slots[i].bytes==setup.files[2].bytes,dontSendNotification);
        }
        repaint();
    }
    bool audition(RigFile model){
        auto setup=proc.rig.setup();setup.nam=true;setup.files[2]=std::move(model);
        auto ok=proc.configureRig(setup);
        status=ok?uiText("Store this model in A or B to compare.","Запомни модель в A или B для сравнения."):proc.rig.status().error;
        timerCallback();repaint();return ok;
    }
public:
    std::function<void()> onBrowse,onClose;
    std::vector<File> files(){
        readIndex();
        std::vector<File> out;
        for(auto& row:all)out.push_back(row.file);
        return out;
    }
    void forget(const File& file){
        readIndex();
        for(auto it=all.begin();it!=all.end();++it)if(it->file==file){
            all.erase(it);save();return;
        }
    }
    explicit NamLibrary(Processor& p,File path=Library::directory().getParentDirectory().getChildFile("captures.json")):proc(p),index(path){
        setComponentID("namLibrary");setWantsKeyboardFocus(true);
        done.setComponentID("closeLibrary");browse.setComponentID("browseTones");
        for(auto* b:{&add,&folder,&stars,&browse,&done,&hear,&remove,&store[0],&play[0],&store[1],&play[1]})addAndMakeVisible(b);
        addAndMakeVisible(list);list.setRowHeight(34);list.setColour(ListBox::backgroundColourId,Colour(0xff111214));
        addAndMakeVisible(query);query.setTextToShowWhenEmpty("Find a capture or folder",Colours::lightgrey);
        query.setComponentID("findNAM");query.onTextChange=[this]{refresh();};
        query.onReturnKey=[this]{if(!shown.empty())load(0);};
        stars.setComponentID("starredNAM");stars.setClickingTogglesState(true);stars.onClick=[this]{refresh();};
        add.onClick=[this]{pick(false);};folder.onClick=[this]{pick(true);};
        hear.onClick=[this]{load(list.getSelectedRow());};
        remove.onClick=[this]{edit(list.getSelectedRow(),true);};
        done.onClick=[this]{setVisible(false);};browse.onClick=[this]{if(onBrowse)onBrowse();};
        for(int i=0;i<2;++i){
            String key=i?"B":"A";
            store[i].setButtonText("Store "+key);play[i].setButtonText("Play "+key);
            store[i].onClick=[this,i]{capture(i);};play[i].onClick=[this,i]{compare(i);};
        }
    }
    ~NamLibrary()override{stopTimer();list.setModel(nullptr);}
    void visibilityChanged()override{
        if(isShowing())startTimerHz(5);else stopTimer();
        if(!isVisible()&&onClose)onClose();
    }
    void open(Colour c,bool direct=false){
        accent=c;
        add.setButtonText(uiText("+ Files","+ Файлы"));folder.setButtonText(uiText("+ Folder","+ Папка"));
        stars.setButtonText(uiText("Favorites","Избранное"));
        done.setButtonText(direct?uiText("Close","Закрыть"):uiText("< Models","К моделям"));
        hear.setButtonText(uiText("Load selected","Загрузить"));
        remove.setButtonText(uiText("Forget","Из списка"));
        remove.setTooltip(uiText("Remove the shortcut and keep the original file.","Убрать из списка. Исходный файл сохранится."));
        query.setTextToShowWhenEmpty(uiText("Find a model or folder","Поиск модели или папки"),Colours::lightgrey);
        for(int i=0;i<2;++i){
            const String key=i?"B":"A";
            store[i].setButtonText(uiText("Store ","Запомнить ")+key);
            play[i].setButtonText(uiText("Play ","Слушать ")+key);
        }
        for(auto* child:getChildren())if(auto* b=dynamic_cast<TextButton*>(child)){
            b->setColour(TextButton::buttonColourId,Colour(0xff323336));b->setColour(TextButton::buttonOnColourId,c);
            b->setColour(TextButton::textColourOffId,Colours::white);b->setColour(TextButton::textColourOnId,Colours::black);
        }
        readIndex();refresh();stamp=-1;timerCallback();
        status=uiText("Lower the volume before switching. A and B last while this editor is open.",
                      "Убавь громкость перед сменой модели. Слоты A и B хранятся до закрытия редактора.");
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    bool keyPressed(const KeyPress& k)override{if(k!=KeyPress::escapeKey)return false;setVisible(false);return true;}
    int count()const{return int(shown.size());}
    void include(const Array<File>& files){
        readIndex();
        auto insert=[this](const File& f){
            if(all.size()>=limit||!f.hasFileExtension("nam")||f.getFullPathName().length()>2048)return;
            for(auto& row:all)if(row.file==f)return;
            all.push_back({f,false});
        };
        auto old=all.size();
        for(auto& f:files){
            if(f.isDirectory()){
                for(auto& item:RangedDirectoryIterator(f,false,"*",File::findFiles)){
                    insert(item.getFile());if(all.size()>=limit)break;
                }
            }else insert(f);
            if(all.size()>=limit)break;
        }
        status=uiText("Models added  /  ","Добавлено моделей  /  ")+String(int(all.size()-old))+
            (all.size()==limit?uiText("    Library full (512).","    Библиотека заполнена (512)."):String());
        query.clear();stars.setToggleState(false,dontSendNotification);save();
    }
    void edit(int row,bool forget){
        if(!isPositiveAndBelow(row,count()))return;
        auto file=shown[size_t(row)].file;
        readIndex();
        for(auto i=all.begin();i!=all.end();++i)if(i->file==file){
            if(forget){all.erase(i);status=uiText("Removed from this list. Source file unchanged.","Убрано из списка. Файл остался на диске.");}
            else i->star=!i->star;
            save();return;
        }
        refresh();
    }
    bool load(int row){
        if(!isPositiveAndBelow(row,count()))return false;
        auto file=shown[size_t(row)].file;
        RigFile model;model.name=file.getFileName();model.source=file;
        FileInputStream stream(file);
        if(!stream.openedOk()||stream.getTotalLength()<=0||stream.getTotalLength()>ExternalRig::limitNam||
           stream.readIntoMemoryBlock(model.bytes,ExternalRig::limitNam+1)!=size_t(stream.getTotalLength())||
           model.bytes.getSize()>ExternalRig::limitNam){
            status=uiText("File missing, empty or over 8 MiB. Add the file again if it moved.","Файл не найден, пуст или больше 8 МиБ. Если файл перемещён, добавь его заново.");repaint();return false;
        }
        return audition(std::move(model));
    }
    bool capture(int i){
        if(!isPositiveAndBelow(i,2))return false;
        auto s=proc.rig.setup();if(!s.nam||s.files[2].bytes.isEmpty())return false;
        slots[i]=std::move(s.files[2]);stamp=-1;timerCallback();
        status=slots[i].online?uiText("Temporary preview. Signing out clears online slots.","При выходе из аккаунта онлайн-модели будут выгружены."):
            uiText("Stored in memory. Play A or B to compare.","Модель в памяти редактора. Нажми «Слушать A» или «Слушать B».");
        return true;
    }
    bool compare(int i){return isPositiveAndBelow(i,2)&&!slots[i].bytes.isEmpty()&&audition(slots[i]);}
    void clearOnline(){for(auto& s:slots)if(s.online)s={};stamp=-1;timerCallback();}
    void resized()override{
        auto b=card();
        auto put=[&](Component& c,int x,int y,int w,int h=34){c.setBounds(b.getX()+x,b.getY()+y,w,h);};
        put(browse,429,15,125);put(done,562,15,110);
        put(query,24,64,290);put(stars,322,64,112);put(add,442,64,108);put(folder,558,64,114);
        put(list,24,109,648,170);put(remove,414,289,90);put(hear,512,289,160);
        for(int i=0;i<2;++i){put(store[i],420,378+44*i,121);put(play[i],550,378+44*i,122);}
    }
    void paintOverChildren(Graphics& g)override{
        if(!shown.empty())return;
        g.setColour(Colours::lightgrey);g.setFont(FontOptions(16.f));
        g.drawText(all.empty()?uiText("Add .nam files or a folder to start your library.","Добавь файлы .nam или папку с моделями."):
                               uiText("No matches. Check search and Favorites.","Нет совпадений. Проверь запрос или фильтр «Избранное»."),
                   list.getBounds(),Justification::centred);
    }
    void paint(Graphics& g)override{
        auto b=card();g.fillAll(Colour(0xc8000000));g.setColour(Colour(0xff242527));g.fillRoundedRectangle(b.toFloat(),14);
        g.setOrigin(b.getPosition());
        auto label=[&](String text,int x,int y,int w,int h,float size,bool bold=false){
            g.setColour(bold?accent:Colour(0xffe6e6e6));g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
            g.drawText(text,x,y,w,h,Justification::centredLeft);
        };
        label(uiText("NAM library","Библиотека NAM"),24,15,390,34,21,true);
        label(String(count())+" / "+String(int(all.size()))+uiText(" files     Click a star to add a favorite."," файлов     Звезда добавляет в избранное."),24,289,384,34,15);
        label(uiText("Model","Модель"),24,335,80,30,16,true);
        label(current.isEmpty()?uiText("Load a .nam file or choose a TONE3000 model","Загрузи файл .nam или выбери модель в TONE3000."):current,108,335,560,30,16);
        for(int i=0;i<2;++i){
            label(i?"B":"A",24,378+44*i,24,34,20,true);
            label(slots[i].name.isEmpty()?uiText("Empty","Пусто"):slots[i].name,58,378+44*i,345,34,16);
        }
        auto off=current.isEmpty()?String():toneBypass(proc);
        label(off.isEmpty()?status:off,24,473,648,42,15,off.isNotEmpty());
    }
};
}
