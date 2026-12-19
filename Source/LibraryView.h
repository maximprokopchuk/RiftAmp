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
    TextButton factory{"Factory"},user{"My tones"},liked{"Favourites"},done{"Done"},save{"Save new"},importFile{"Import"},exportFile{"Export"};
    ComboBox amp;
    ListBox list{"Preset list",this};
    int group=0;
    String notice;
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
        if(e.x>=38&&isPositiveAndBelow(i,getNumRows()))setVisible(false);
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
                report("Could not save favourites.");return;
            }
            stars=next;filter();return;
        }
        if(e.id>=0)proc.applyPreset(e.id,true);
        else if(!proc.recall(Library::parse(e.file))){report("Cannot read this preset.");return;}
        name.setText(e.name,false);
        report(proc.rig.setup().nam?"NAM is active. Turn NAM off to hear the selected amp.":"Playing   /   "+e.name);
        getParentComponent()->repaint();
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
            if(proc.library.custom?(e.id<0&&e.name==proc.patchName()):e.id==proc.getCurrentProgram()){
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
            int head=roundToInt(float(data["values"]["ampModel"])*(headCount-1));
            all.push_back({-1,file.getFileName(),data["name"].toString(),"User",jlimit(0,headCount-1,head),file});
        }
        filter();
    }
    void storeTone(const var& data){
        if(!Library::valid(data)){report("Enter a preset name or choose a valid .rift file.");return;}
        auto file=root.getChildFile(Uuid().toString()+".rift");
        if(!Library::save(file,data)){report("Cannot write to the preset folder.");return;}
        group=1;query.setText({},false);amp.setSelectedId(1,dontSendNotification);scan();
        report("Saved   /   "+data["name"].toString());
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
                if(!writing){safe->storeTone(Library::parse(f));return;}
                auto out=f.withFileExtension("rift");
                if(out!=f&&out.exists()){safe->report("That file exists. Choose the .rift file explicitly.");return;}
                safe->report(Library::save(out,data)?"Exported   /   "+out.getFileName():"Export failed.");
            });
    }
public:
    explicit LibraryView(Processor& p,File directory=Library::directory()):proc(p),root(directory){
        setComponentID("library");setWantsKeyboardFocus(true);
        for(auto* b:{&factory,&user,&liked,&save,&importFile,&exportFile,&done}){
            b->setComponentID(b->getButtonText());addAndMakeVisible(b);
        }
        factory.onClick=[this]{group=0;filter();};user.onClick=[this]{group=1;filter();};
        liked.onClick=[this]{group=2;filter();};done.onClick=[this]{setVisible(false);};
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
        amp.addItem("All amps",1);
        for(int i=0;i<headCount;++i)amp.addItem(headNames[i],i+2);
        amp.setSelectedId(1,dontSendNotification);
        amp.onChange=[this]{filter();};addAndMakeVisible(amp);
        list.setRowHeight(39);list.setComponentID("tones");addAndMakeVisible(list);
        list.setColour(ListBox::backgroundColourId,Colour(0xff171718));
        save.onClick=[this]{storeTone(proc.patch(name.getText()));};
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
        save.setButtonText(uiText("Save new","Сохранить"));
        importFile.setButtonText(uiText("Import","Импорт"));
        exportFile.setButtonText(uiText("Export","Экспорт"));

        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
        accent=proc.palette().accent;
        for(auto* b:{&factory,&user,&liked,&save,&importFile,&exportFile,&done}){
            b->setColour(TextButton::buttonColourId,b==&save?accent:Colour(0xff363433));
            b->setColour(TextButton::buttonOnColourId,accent);
            b->setColour(TextButton::textColourOffId,b==&save?Colours::black:Colours::white);
            b->setColour(TextButton::textColourOnId,Colours::black);
        }
        name.setText(proc.patchName(),false);query.setText({},false);
        amp.setSelectedId(1,dontSendNotification);group=proc.library.custom?1:0;
        scan();report(uiText("Click a star to favourite. Click a row to listen. Double-click to return.","Звезда добавит в избранное. Щелчок для прослушивания, двойной щелчок для возврата."));
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        setVisible(false);return true;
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
        save.setBounds(row.removeFromRight(103));row.removeFromRight(7);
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
        g.drawText(uiText("Save and export the current tone. Local files, NAM and drum parts stay in this project.","Сохрани или экспортируй звук. Файлы, NAM и барабаны остаются в проекте."),x,b.getBottom()-45,w,25,Justification::centredLeft);
        g.setFont(FontOptions(12,Font::bold));
        g.drawText(String(getNumRows())+uiText("   TONES","   ЗВУКОВ"),x+44,y,132,27,Justification::centredLeft);
        g.drawText(uiText("STYLE","СТИЛЬ"),x+w-302,y,130,27,Justification::centredLeft);
        g.drawText(uiText("AMP","УСИЛИТЕЛЬ"),x+w-153,y,120,27,Justification::centredLeft);
    }
};
}
