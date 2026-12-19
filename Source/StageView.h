#pragma once
#include "UiLanguage.h"
#include "StageSet.h"
namespace rift {
// Editor / MIDI dispatch on the message thread. No callbacks from processBlock.
class StageView final:public Component,private ListBoxModel,private Timer,public FileDragAndDropTarget {
    using Box=Rectangle<float>;
    struct Ink {
        Colour accent,fg,muted,edge,base,panel,black;
    } c;
    static void text(Graphics& g,Box b,const String& s,float px,Colour col,bool heavy=true,
                     int align=Justification::centredLeft,float tracking=.01f){
        g.setColour(col);g.setFont(FontOptions(px,heavy?Font::bold:Font::plain).withKerningFactor(tracking));
        g.drawFittedText(s,b.toNearestInt(),Justification(align),1,.65f);
    }
    static void tile(Graphics& g,Box b,Colour bg,Colour edge,float radius=11){
        g.setColour(bg);g.fillRoundedRectangle(b,radius);
        g.setColour(edge);g.drawRoundedRectangle(b.reduced(.65f),radius,1.3f);
    }
    struct Pad final:TextButton {
        Ink ink;
        int scene=-1;
        bool primary=false;
        explicit Pad(String name={}):TextButton(name){
            setComponentID("stage"+name.removeCharacters(" "));setTitle(name);
            setMouseCursor(MouseCursor::PointingHandCursor);
        }
        void paintButton(Graphics& g,bool over,bool down)override{
            const bool enabled=isEnabled(),on=enabled&&(primary||getToggleState());
            auto b=getLocalBounds().toFloat();
            auto fg=on?ink.black:enabled?ink.fg:ink.muted.withAlpha(.55f);
            auto bg=on?ink.accent:ink.panel;
            if(enabled&&(over||down))bg=bg.interpolatedWith(ink.fg,down?.22f:.1f);
            tile(g,b,bg,on||over||hasKeyboardFocus(false)?ink.accent:ink.edge,7);
            if(scene>=0){
                const float h=b.getHeight();
                StageView::text(g,{0,h*.05f,b.getWidth(),h*.63f},String(scene+1),h*.6f,fg,true,Justification::centred);
                StageView::text(g,{7,h*.64f,b.getWidth()-14,h*.26f},enabled?getButtonText():uiText("EMPTY","ПУСТО"),
                     h*.157f,fg,true,Justification::centred);
            }else StageView::text(g,b.reduced(4),getButtonText(),jmin(b.getWidth()*.16f,b.getHeight()*.41f),fg,true,Justification::centred);
        }
    };
    Processor& p;
    File root;
    StageSet set;
    ListBox songs{"Stage set list",this};
    Pad close{"Done"},edit{"Edit set"},prev{"Previous"},next{"Next"},scenes[4];
    Pad earlier{"Move up"},later{"Move down"},remove{"Remove"},undo{"Undo"},reload{"Reload"};
    Pad current{"Use current"},importTone{"Open .rift"},update{"Update song"},add{"+ Add song"};
    ComboBox sound;
    TextEditor title;
    std::unique_ptr<FileChooser> chooser;
    String activeId,played,notice;
    var embedded;
    bool editing=false,isError=false,nam=false,hasBank=false;
    int selected=-1,previousEdit=-1,skin=-1,revision=-1;
    String drawnPatch;
    int drawnScene=-2,drawnHead=-1,drawnChannel=-1,drawnProgram=-1,playedProgram=-1;
    std::array<var,4> playedBank{};
    bool bypassed=false;
    float scale()const{return jmax(.01f,jmin(getWidth()/960.f,getHeight()/730.f));}
    Point<float> origin()const{return {(getWidth()-960*scale())*.5f,(getHeight()-730*scale())*.5f};}
    static String number(int n){return String(n).paddedLeft('0',2);}
    int active()const{
        for(int i=0;i<set.size();i++)if(set.songs()[size_t(i)].id==activeId)return i;
        return -1;
    }
    void report(String s,bool error=false){notice=s;isError=error;repaint();}
    void style(){
        skin=p.skin.load();
        const auto& t=Theme::get(skin);
        c={t.accent,t.text,t.tint(0xffbeb8b3),t.tint(0xff46433e),t.tint(0xff141313),t.tint(0xff232220),t.tint(0xff0d0c0c)};
        for(auto* child:getChildren())if(auto* pad=dynamic_cast<Pad*>(child))pad->ink=c;
        title.setColour(TextEditor::textColourId,c.fg);
        title.setColour(TextEditor::backgroundColourId,c.black);
        title.setColour(TextEditor::outlineColourId,c.edge);
        title.setColour(TextEditor::focusedOutlineColourId,c.accent);
        sound.setColour(ComboBox::textColourId,c.fg);
        sound.setColour(ComboBox::backgroundColourId,c.black);
        sound.setColour(ComboBox::outlineColourId,c.edge);
        sound.setColour(ComboBox::arrowColourId,c.accent);
        songs.setColour(ListBox::backgroundColourId,c.black);songs.repaint();repaint();
    }
    void timerCallback()override{
        if(!isVisible())return;
        if(skin!=p.skin.load())style();
        auto scene=p.activeScene(),head=p.ampModel->getIndex(),channelID=int(p.read(channel));
        auto patch=p.patchName();
        const auto route=p.route();
        const bool bypass=p.read(power)<.5f||(route.advanced&&(route.skipped&(1<<Route::Amplifier)));
        const bool bank=p.hasScene(0)||p.hasScene(1)||p.hasScene(2)||p.hasScene(3);
        if(drawnScene!=scene||drawnHead!=head||drawnChannel!=channelID||drawnPatch!=patch||
           revision!=p.rig.revision.load()||drawnProgram!=p.getCurrentProgram()||bypassed!=bypass||hasBank!=bank){
            bypassed=bypass;hasBank=bank;drawnProgram=p.getCurrentProgram();
            drawnScene=scene;drawnHead=head;drawnChannel=channelID;drawnPatch=patch;
            revision=p.rig.revision.load();nam=p.rig.setup().nam;
            songs.repaint();repaint();
        }
        for(int i=0;i<4;i++){
            auto name=p.scenes.read(i)["name"].toString();
            scenes[i].setButtonText(name);
            scenes[i].setTitle("Scene "+String(i+1)+" "+name);
            scenes[i].setEnabled(p.hasScene(i));
            scenes[i].setToggleState(i==scene,dontSendNotification);
        }
    }
    bool matches()const{
        if(active()<0)return false;
        if(!isPositiveAndBelow(drawnScene,4))return drawnPatch==played&&drawnProgram==playedProgram;
        const auto& original=playedBank[size_t(drawnScene)];
        return original.isObject()&&p.scenes.read(drawnScene).getDynamicObject()==original.getDynamicObject();
    }
    void buttons(){
        prev.setEnabled(set.size()>0&&active()!=0);
        next.setEnabled(set.size()>0&&active()<set.size()-1);
        earlier.setEnabled(selected>0);later.setEnabled(selected>=0&&selected<set.size()-1);
        remove.setEnabled(set.contains(selected));update.setEnabled(set.contains(selected));
        add.setEnabled(set.size()<StageSet::limit&&set.loaded());undo.setEnabled(set.canUndo());
        songs.updateContent();songs.repaint();repaint();
    }
    void assign(const var& data){
        if(!Library::valid(data)||!Scenes::valid(data)){report("Cannot read this .rift sound.",true);return;}
        embedded=data;
        if(sound.indexOfItemId(numPresets+1)<0)sound.addItem("Snapshot",numPresets+1);
        sound.changeItemText(numPresets+1,"Saved tone   /   "+data["name"].toString());
        sound.setSelectedId(numPresets+1,dontSendNotification);
        if(title.getText().trim().isEmpty())title.setText(data["name"].toString(),false);
    }
    void select(int i){
        selected=set.contains(i)?i:-1;
        if(selected>=0){
            songs.selectRow(selected);songs.scrollToEnsureRowIsOnscreen(selected);
        }else songs.deselectAllRows();
        if(editing){
            sound.clear(dontSendNotification);
            for(int j=0;j<numPresets;j++)
                sound.addItem(number(j+1)+"   "+presets[j]+"   /   "+headNames[presetHead(j)],j+1);
            embedded=var{};
            if(selected<0){title.clear();sound.setSelectedId(1,dontSendNotification);}
            else{
                auto& row=set.songs()[size_t(i)];
                title.setText(row.title,false);
                if(row.program<0)assign(row.tone);
                else sound.setSelectedId(row.program+1,dontSendNotification);
            }
        }
        buttons();
    }
    void mode(bool value){
        editing=value;edit.setButtonText(value?uiText("Perform","Играть"):uiText("Edit set","Правка"));edit.setTitle(edit.getButtonText());
        for(auto* pad:{&earlier,&later,&remove,&undo,&reload,&current,&importTone,&update,&add})pad->setVisible(value);
        sound.setVisible(value);title.setVisible(value);
        for(auto* pad:{&scenes[0],&scenes[1],&scenes[2],&scenes[3],&prev,&next})pad->setVisible(!value);
        report({});select(editing?jmax(0,active()):active());
    }
    void write(StageSet::Rows rows,int index){
        if(!set.commit(std::move(rows))){report(set.error(),true);return;}
        previousEdit=selected;select(index);report("Saved on this device.");
    }
    void save(bool append){
        auto rows=set.songs();
        if(!append&&!set.contains(selected))return;
        StageSet::Song song;
        song.title=title.getText().trim();
        if(sound.getSelectedId()==numPresets+1)song.tone=embedded;
        else song.program=sound.getSelectedId()-1;
        if(song.title.isEmpty()&&sound.getSelectedId()>0)song.title=song.sound();
        const int to=append?set.size():selected;
        if(append)rows.push_back(song);
        else{
            const auto& old=rows[size_t(selected)];
            if(old.program==song.program&&old.tone.getDynamicObject()==song.tone.getDynamicObject())song.id=old.id;
            rows[size_t(selected)]=std::move(song);
        }
        write(std::move(rows),to);
    }
    void move(int delta){
        if(!set.contains(selected)||!set.contains(selected+delta))return;
        auto rows=set.songs();
        std::swap(rows[size_t(selected)],rows[size_t(selected+delta)]);
        write(std::move(rows),selected+delta);
    }
    void fileTone(const File& file){
        if(!file.hasFileExtension("rift")){report("Choose a .rift file.",true);return;}
        auto data=StageSet::importTone(file);
        if(!Library::valid(data)||!Scenes::valid(data)){report("Cannot read this .rift sound.",true);return;}
        assign(data);report("Choose Update song or Add song to keep this sound.");
    }
    void browse(){
        chooser=std::make_unique<FileChooser>("Choose a RIFT sound",root,"*.rift");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [self=Component::SafePointer<StageView>(this)](const FileChooser& box){
                if(self&&self->editing&&box.getResult()!=File{})self->fileTone(box.getResult());
            });
    }
    int getNumRows()override{return set.size();}
    void choose(int i){if(editing)select(i);else playSong(i);}
    void listBoxItemClicked(int i,const MouseEvent&)override{choose(i);}
    void returnKeyPressed(int i)override{choose(i);}
    void paintListBoxItem(int i,Graphics& g,int w,int h,bool)override{
        if(!set.contains(i))return;
        auto& row=set.songs()[size_t(i)];
        float s=scale();
        g.addTransform(AffineTransform::scale(s));
        float width=w/s,height=h/s;
        bool live=matches()&&i==active(),marked=editing?i==selected:live;
        if(marked)tile(g,{0,2,width-4,height-4},c.accent.withAlpha(.13f),c.accent,7);
        else{g.setColour(c.edge.withAlpha(.6f));g.drawLine(13,height-1,width-14,height-1,1);}
        text(g,{11,0,39,height},number(i+1),18,marked?c.accent:c.muted);
        text(g,{54,8,width-78,28},row.title,21,marked?c.accent:c.fg);
        String caption=row.sound();
        if(row.program>=0){
            String model=headNames[presetHead(row.program)];
            caption=model+"   /   "+(row.title==caption?String(genres[row.program]):caption);
        }else if(row.title==caption){
            int stored=0;
            if(auto* slots=row.tone["scenes"].getArray())for(auto& tone:*slots)stored+=tone.isObject()?1:0;
            caption=stored?"Saved tone   /   "+String(stored)+(stored==1?" scene":" scenes"):"Saved tone";
        }
        text(g,{54,35,width-78,22},caption,16,c.muted,false);
        if(live){g.setColour(c.accent);g.fillEllipse(width-21,height*.5f-4,8,8);}
    }
public:
    explicit StageView(Processor& proc,File directory=Library::directory()):p(proc),root(directory),set(root){
        setComponentID("stage");setTitle("Stage");setOpaque(true);setWantsKeyboardFocus(true);
        for(auto* b:{&close,&edit,&prev,&next,&earlier,&later,&remove,&undo,&reload,&current,&importTone,&update,&add})addAndMakeVisible(b);
        next.primary=add.primary=true;
        for(int i=0;i<4;i++){
            auto& pad=scenes[i];pad.scene=i;
            pad.setTitle("Scene "+String(i+1));pad.setComponentID("stageScene"+String(i+1));
            pad.onClick=[this,i]{
                if(p.hasScene(i)&&p.recallScene(i)){report({});timerCallback();}
                else report("Scene unavailable.",true);
            };
            addAndMakeVisible(pad);
        }
        addAndMakeVisible(songs);addAndMakeVisible(title);addAndMakeVisible(sound);
        songs.setComponentID("stageList");songs.setMultipleSelectionEnabled(false);
        title.setComponentID("stageTitle");title.setTitle("Song title");title.setInputRestrictions(48);
        title.setTextToShowWhenEmpty("Song name",Colours::grey);
        sound.setComponentID("stageSound");sound.setTitle("Song sound");
        close.onClick=[this]{setVisible(false);};
        edit.onClick=[this]{mode(!editing);};
        prev.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};
        earlier.onClick=[this]{move(-1);};later.onClick=[this]{move(1);};
        remove.onClick=[this]{
            if(!set.contains(selected))return;
            auto rows=set.songs();rows.erase(rows.begin()+selected);
            write(std::move(rows),jmin(selected,set.size()-2));
        };
        undo.onClick=[this]{
            if(set.undo()){select(previousEdit);report("Last edit undone.");}
            else report(set.error(),true);
        };
        reload.onClick=[this]{
            if(set.load()){select(0);report("Reloaded from this device.");}
            else report(set.error(),true);
        };
        current.onClick=[this]{report("Choose Update song or Add song to keep this sound.");assign(p.patch(p.patchName()));};
        importTone.onClick=[this]{browse();};
        update.onClick=[this]{save(false);};add.onClick=[this]{save(true);};
        style();mode(false);
    }
    void open(){
        close.setButtonText(uiText("Done","Готово"));
        prev.setButtonText(uiText("Previous","Назад"));
        next.setButtonText(uiText("Next","Вперёд"));
        earlier.setButtonText(uiText("Move up","Вверх"));
        later.setButtonText(uiText("Move down","Вниз"));
        remove.setButtonText(uiText("Remove","Удалить"));
        undo.setButtonText(uiText("Undo","Отмена"));
        reload.setButtonText(uiText("Reload","Вернуть"));
        current.setButtonText(uiText("Use current","Текущий"));
        importTone.setButtonText(uiText("Open .rift","Из .rift"));
        update.setButtonText(uiText("Update song","Обновить"));
        add.setButtonText(uiText("+ Add song","+ Песня"));

        setVisible(true);toFront(true);
        if(isShowing())grabKeyboardFocus();
        const bool ok=set.loaded()||set.load();
        mode(false);if(!ok)report(set.error(),true);
        timerCallback();
    }
    void visibilityChanged()override{if(isVisible())startTimerHz(12);else stopTimer();}
    bool playSong(int i){
        if(!set.contains(i))return false;
        const auto& song=set.songs()[size_t(i)];
        if(song.program>=0){
            p.applyPreset(song.program,true);
            p.scenes.replace({});p.dirty();
        }
        else if(!p.recall(song.tone)){report("Sound unavailable. Previous song kept.",true);return false;}
        activeId=song.id;played=p.patchName();playedProgram=p.getCurrentProgram();
        for(int n=0;n<4;n++)playedBank[size_t(n)]=p.scenes.read(n);
        if(!editing)select(i);
        report({});buttons();timerCallback();
        if(auto* parent=getParentComponent())parent->repaint();
        return true;
    }
    bool step(int direction){
        if(!set.loaded()&&!set.load()){report(set.error(),true);return false;}
        if(!direction||!set.size())return false;
        int i=active();
        if(i<0)return playSong(direction>0?0:set.size()-1);
        return playSong(i+(direction>0?1:-1));
    }
    bool isInterestedInFileDrag(const StringArray& files)override{
        return editing&&files.size()==1&&files[0].endsWithIgnoreCase(".rift");
    }
    void filesDropped(const StringArray& files,int,int)override{
        if(isInterestedInFileDrag(files))fileTone(File(files[0]));
    }
    bool keyPressed(const KeyPress& key)override{
        if(key==KeyPress::escapeKey){if(editing)mode(false);else setVisible(false);return true;}
        if(editing||key.getModifiers().isAnyModifierKeyDown())return false;
        if(key==KeyPress::leftKey||key==KeyPress::rightKey){step(key==KeyPress::leftKey?-1:1);return true;}
        int n=key.getKeyCode()-'1';
        if(isPositiveAndBelow(n,4)){if(scenes[n].isEnabled())scenes[n].onClick();return true;}
        return false;
    }
    void resized()override{
        auto place=[&](Component& child,Box b){child.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());};
        place(edit,{651,17,161,49});place(close,{824,17,111,49});
        songs.setRowHeight(roundToInt(65*scale()));place(songs,{30,151,309,488});
        place(prev,{373,556,254,90});place(next,{639,556,296,90});
        for(int i=0;i<4;i++)place(scenes[i],{373.f+i*143,405,133,126});
        place(title,{400,184,508,50});
        place(sound,{400,294,508,47});
        place(current,{400,350,249,43});place(importTone,{659,350,249,43});
        place(update,{400,420,249,54});place(add,{659,420,249,54});
        place(earlier,{400,535,163,43});place(later,{573,535,163,43});place(remove,{746,535,162,43});
        place(undo,{400,590,249,43});place(reload,{659,590,249,43});
        title.setFont(FontOptions(22*scale()));title.setIndents(roundToInt(12*scale()),roundToInt(10*scale()));
    }
    void paint(Graphics& g)override{
        g.fillAll(c.base);g.addTransform(AffineTransform::scale(scale()).translated(origin().x,origin().y));
        for(int i=0;i<3;i++){
            Path stripe;stripe.addRectangle(43.f+i*12,29.f,8.f,27.f);
            g.setColour(c.accent);g.fillPath(stripe,AffineTransform::shear(-.34f,0));
        }
        text(g,{85,17,232,48},uiText("STAGE","КОНЦЕРТ"),34,c.fg,true,Justification::centredLeft,.12f);
        if(bypassed)text(g,{277,17,331,48},uiText("AMP BYPASSED","УСИЛИТЕЛЬ В ОБХОДЕ"),21,Colour(0xffff8978),true,Justification::centred,.08f);
        g.setColour(c.edge);g.drawLine(23,84,935,84);
        tile(g,{22,107,326,547},c.black,c.edge);
        text(g,{41,112,212,37},uiText("SET LIST","СЕТ-ЛИСТ"),16,c.muted,true,Justification::centredLeft,.13f);
        text(g,{222,112,102,37},String(set.size())+(set.size()==1?uiText(" SONG"," ТРЕК"):uiText(" SONGS"," В СПИСКЕ")),14,c.muted,true,Justification::centredRight,.06f);
        if(!set.size())text(g,{50,330,264,42},uiText("No songs yet","Пока нет песен"),24,c.muted,true,Justification::centred);
        if(editing){
            tile(g,{373,107,562,547},c.panel,c.edge);
            text(g,{400,127,400,40},selected>=0?uiText("EDIT SONG   /   ","ПРАВКА   /   ")+number(selected+1):uiText("NEW SONG","НОВАЯ ПЕСНЯ"),20,c.accent,true,Justification::centredLeft,.08f);
            text(g,{400,254,410,32},uiText("FACTORY OR SAVED TONE","ЗАВОДСКОЙ ИЛИ СВОЙ ПРЕСЕТ"),16,c.muted,true,Justification::centredLeft,.09f);
            g.setColour(c.edge);g.drawLine(400,507,908,507);
        }else{
            const int pos=active();
            const bool match=matches();
            tile(g,{373,107,562,241},c.black,c.edge);
            Graphics::ScopedSaveState save(g);
            for(int j=0;j<17;j++){
                Path wire;
                for(int i=0;i<=105;i++){
                    float x=673+2.42f*i,z=float(i)/105;
                    float y=207+5.f*j+z*(31*std::sin(7*z+.1f*j)+13*std::sin(23*z+j*.09f));
                    if(i)wire.lineTo(x,y);else wire.startNewSubPath(x,y);
                }
                g.setColour(c.accent.withAlpha(.06f));g.strokePath(wire,PathStrokeType(1.f));
            }
            text(g,{397,123,338,38},match?uiText("SONG   ","ПЕСНЯ   ")+number(pos+1)+"   /   "+number(set.size()):uiText("CURRENT TONE","ТЕКУЩИЙ ЗВУК"),
                 18,c.accent,true,Justification::centredLeft,.1f);
            if(drawnScene>=0)text(g,{735,123,174,38},uiText("SCENE   ","СЦЕНА   ")+String(drawnScene+1),18,c.accent,true,Justification::centredRight,.1f);
            String name=match?set.songs()[size_t(pos)].title:drawnPatch;
            text(g,{395,158,514,83},name,62,c.fg,true,Justification::centredLeft,-.035f);
            auto head=nam?"NAM":headNames[jlimit(0,headCount-1,drawnHead)];
            text(g,{399,247,501,34},String(head)+"    /    "+channels[jlimit(0,2,drawnChannel)],24,c.accent);
            text(g,{399,287,508,39},match?uiText("Tone    /    ","Звук    /    ")+drawnPatch:uiText("Select a song to recall its sound.","Выбери песню для загрузки звука."),19,c.muted,false);
            text(g,{374,356,160,40},uiText("SCENES","СЦЕНЫ"),16,c.muted,true,Justification::centredLeft,.11f);
            if(!hasBank)
                text(g,{528,356,405,40},uiText("Use a saved tone with scenes","Выбери пресет со сценами"),17,c.muted,false,Justification::centredRight);
            else text(g,{560,356,373,40},uiText("KEYS    1    2    3    4","КЛАВИШИ    1    2    3    4"),15,c.muted,true,Justification::centredRight,.06f);
        }
        g.setColour(c.edge);g.drawLine(23,679,935,679);
        auto info=notice;
        if(info.isEmpty()){
            if(editing)info="Edit a row or add a new song. Drop a .rift file to copy its sound and scenes.";
            else if(hasBank&&active()<0&&set.size())info="Changing songs replaces your scenes. Save them first with Edit set  /  Use current.";
            else if(active()+1<set.size())info="UP NEXT     /     "+set.songs()[size_t(active()+1)].title;
            else info=set.size()?"End of set":"Use Edit set to add your first song.";
        }
        text(g,{27,686,908,38},info,18,isError?Colour(0xffff8978):c.muted);
    }
};
}
