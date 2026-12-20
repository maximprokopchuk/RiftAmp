#pragma once
#include "SceneView.h"
#include "StageSet.h"
namespace rift {
// Editor / MIDI dispatch on the message thread. No callbacks from processBlock.
class StageView final:public Component,private LiveStyle,private ListBoxModel,private Timer,public FileDragAndDropTarget {
    Processor& p;
    File root;
    StageSet set;
    ListBox songs{"Stage set list",this};
    Pad close{"Done"},edit{"Edit set"},prev{"Previous"},next{"Next"},scenes[4];
    Pad bank{"Scenes"},perform{"Perform"},discard{"Discard"};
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
        applyLiveStyle(*this,Theme::get(skin));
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
        auto scene=p.activeScene(),head=p.currentHead(),channelID=int(p.read(channel));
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
    bool bankChanged()const{
        if(active()<0)return true;
        for(int i=0;i<4;i++)if(playedBank[size_t(i)].getDynamicObject()!=p.scenes.read(i).getDynamicObject())return true;
        return false;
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
    bool draft()const{
        if(!editing)return false;
        int choice=sound.getSelectedId();
        if(!set.contains(selected))return title.getText().isNotEmpty()||choice!=1;
        const auto& row=set.songs()[size_t(selected)];
        if(title.getText()!=row.title)return true;
        if(row.program>=0)return choice!=row.program+1;
        return choice!=factory::end+1||embedded.getDynamicObject()!=row.tone.getDynamicObject();
    }
    // Guard every navigation and list action that would rebuild the fields.
    bool canLeave(){
        if(!draft())return true;
        if(set.contains(selected))songs.selectRow(selected);else songs.deselectAllRows();
        discard.setVisible(true);
        report(uiText("Unsaved song. Update, add or discard the draft first.",
                      "Есть правки. Обнови песню, добавь новую или сбрось черновик."),true);
        return false;
    }
    void assign(const var& data){
        if(!Library::valid(data)||!Scenes::valid(data)){report(uiText("Cannot read this .rift sound.","Не удалось прочитать .rift. Проверь файл и размер до 64 КБ."),true);return;}
        embedded=data;
        if(sound.indexOfItemId(factory::end+1)<0)sound.addItem("Snapshot",factory::end+1);
        sound.changeItemText(factory::end+1,uiText("Saved tone   /   ","Копия звука   /   ")+data["name"].toString());
        sound.setSelectedId(factory::end+1,dontSendNotification);
        if(title.getText().trim().isEmpty())title.setText(data["name"].toString(),false);
    }
    void select(int i){
        discard.setVisible(false);selected=set.contains(i)?i:-1;
        if(selected>=0){
            songs.selectRow(selected);songs.scrollToEnsureRowIsOnscreen(selected);
        }else songs.deselectAllRows();
        if(editing){
            sound.clear(dontSendNotification);
            for(int j=0;j<factory::size;j++)
                sound.addItem(number(j+1)+"   "+factory::bank[j].name+"   /   "+headNames[factory::head(j)],factory::first+j+1);
            embedded=var{};
            if(selected<0){title.setText({},false);sound.setSelectedId(factory::first+1,dontSendNotification);}
            else{
                auto& row=set.songs()[size_t(i)];
                title.setText(row.title,false);
                if(row.program<0)assign(row.tone);
                else {
                    if(row.program<factory::first)sound.addItem(factory::name(row.program),row.program+1);
                    sound.setSelectedId(row.program+1,dontSendNotification);
                }
            }
        }
        buttons();
    }
    void mode(bool value){
        editing=value;edit.setButtonText(value?uiText("Perform","Играть"):uiText("Edit set","Править сет"));edit.setTitle(edit.getButtonText());
        for(auto* pad:{&earlier,&later,&remove,&undo,&reload,&current,&importTone,&update,&add})pad->setVisible(value);
        sound.setVisible(value);title.setVisible(value);
        for(auto* pad:{&scenes[0],&scenes[1],&scenes[2],&scenes[3],&prev,&next})pad->setVisible(!value);
        report({});select(editing?jmax(0,active()):active());
    }
    void write(StageSet::Rows rows,int index){
        if(!set.commit(std::move(rows))){report(set.error(),true);return;}
        previousEdit=selected;select(index);report(uiText("Saved on this device.","Сет-лист сохранён на устройстве."));
    }
    void save(bool append){
        auto rows=set.songs();
        if(!append&&!set.contains(selected))return;
        StageSet::Song song;
        song.title=title.getText().trim();
        if(sound.getSelectedId()==factory::end+1)song.tone=embedded;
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
        if(!canLeave()||!set.contains(selected)||!set.contains(selected+delta))return;
        auto rows=set.songs();
        std::swap(rows[size_t(selected)],rows[size_t(selected+delta)]);
        write(std::move(rows),selected+delta);
    }
    void fileTone(const File& file){
        if(!file.hasFileExtension("rift")){report(uiText("Choose a .rift file.","Выбери файл .rift."),true);return;}
        auto data=StageSet::importTone(file);
        if(!Library::valid(data)||!Scenes::valid(data)){report(uiText("Cannot read this .rift sound.","Не удалось прочитать .rift. Проверь файл и размер до 64 КБ."),true);return;}
        assign(data);report(uiText("Choose Update song or Add song to keep this sound.","Чтобы сохранить звук, обнови песню или добавь новую."));
    }
    void browse(){
        chooser=std::make_unique<FileChooser>(uiText("Choose a RIFT sound","Выбери пресет RIFT"),root,"*.rift");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [self=Component::SafePointer<StageView>(this)](const FileChooser& box){
                if(self&&self->editing&&box.getResult()!=File{})self->fileTone(box.getResult());
            });
    }
    int getNumRows()override{return set.size();}
    void choose(int i){if(!editing)playSong(i);else if(canLeave()){select(i);report({});}}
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
            String model=headNames[factory::storedHead(row.program)];
            caption=model+"   /   "+(row.title==caption?String(row.program<factory::first?genres[row.program]:factory::bank[row.program-factory::first].genre):caption);
        }else if(row.title==caption){
            int stored=0;
            if(auto* slots=row.tone["scenes"].getArray())for(auto& tone:*slots)stored+=tone.isObject()?1:0;
            caption=uiText("Saved tone","Копия звука");if(stored)caption+=uiText("   /   Scenes  ","   /   Сцен  ")+String(stored);
        }
        text(g,{54,35,width-78,22},caption,16,c.muted,false);
        if(live){g.setColour(c.accent);g.fillEllipse(width-21,height*.5f-4,8,8);}
    }
public:
    std::function<void()> showScenes;
    explicit StageView(Processor& proc,File directory=Library::directory()):p(proc),root(directory),set(root){
        setComponentID("stage");setTitle("Stage");setOpaque(true);setWantsKeyboardFocus(true);
        for(auto* b:{&bank,&perform,&discard,&close,&edit,&prev,&next,&earlier,&later,&remove,&undo,&reload,&current,&importTone,&update,&add})addAndMakeVisible(b);
        next.primary=add.primary=true;
        for(int i=0;i<4;i++){
            auto& pad=scenes[i];pad.scene=i;
            pad.setTitle("Scene "+String(i+1));pad.setComponentID("stageScene"+String(i+1));
            pad.onClick=[this,i]{
                if(p.hasScene(i)&&p.recallScene(i)){report({});timerCallback();}
                else report(uiText("Scene unavailable.","Сцена недоступна."),true);
            };
            addAndMakeVisible(pad);
        }
        addAndMakeVisible(songs);addAndMakeVisible(title);addAndMakeVisible(sound);
        songs.setComponentID("stageList");songs.setMultipleSelectionEnabled(false);
        title.setComponentID("stageTitle");title.setTitle("Song title");title.setInputRestrictions(48);
        title.setTextToShowWhenEmpty("Song name",Colours::grey);
        sound.setComponentID("stageSound");sound.setTitle("Song sound");
        sound.onChange=[this]{repaint();};
        close.onClick=[this]{if(canLeave())setVisible(false);};
        edit.onClick=[this]{if(canLeave())mode(!editing);};
        perform.setToggleState(true,dontSendNotification);
        perform.onClick=[this]{if(editing&&canLeave())mode(false);};
        bank.onClick=[this]{if(showScenes&&canLeave()){setVisible(false);showScenes();}};
        discard.onClick=[this]{select(selected);report(uiText("Draft discarded.","Черновик сброшен."));};
        title.onEscapeKey=[this]{keyPressed(KeyPress(KeyPress::escapeKey));};
        prev.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};
        earlier.onClick=[this]{move(-1);};later.onClick=[this]{move(1);};
        remove.onClick=[this]{
            if(!canLeave()||!set.contains(selected))return;
            auto rows=set.songs();rows.erase(rows.begin()+selected);
            write(std::move(rows),jmin(selected,set.size()-2));
        };
        undo.onClick=[this]{
            if(!canLeave())return;
            if(set.undo()){select(previousEdit);report(uiText("Last edit undone.","Последняя правка отменена."));}
            else report(set.error(),true);
        };
        reload.onClick=[this]{
            if(!canLeave())return;
            if(set.load()){select(0);report(uiText("Reloaded from this device.","Сет-лист заново загружен с устройства."));}
            else report(set.error(),true);
        };
        current.onClick=[this]{report(uiText("Choose Update song or Add song to keep this sound.","Чтобы сохранить звук, обнови песню или добавь новую."));assign(p.patch(p.patchName()));};
        importTone.onClick=[this]{browse();};
        update.onClick=[this]{save(false);};add.onClick=[this]{save(true);};
        style();mode(false);
    }
    void open(){
        if(isVisible()&&editing&&!canLeave())return;
        bank.setButtonText(uiText("Scenes","Сцены"));
        perform.setButtonText(uiText("Stage","Концерт"));
        discard.setButtonText(uiText("Discard draft","Сбросить черновик"));
        title.setTextToShowWhenEmpty(uiText("Song name","Название песни"),Colours::grey);
        title.setTitle(uiText("Song name","Название песни"));
        sound.setTitle(uiText("Song sound","Звук песни"));
        close.setButtonText(uiText("Done","Готово"));
        prev.setButtonText(uiText("Previous","Назад"));
        next.setButtonText(uiText("Next","Вперёд"));
        earlier.setButtonText(uiText("Move up","Вверх"));
        later.setButtonText(uiText("Move down","Вниз"));
        remove.setButtonText(uiText("Remove","Удалить"));
        undo.setButtonText(uiText("Undo","Отмена"));
        reload.setButtonText(uiText("Reload","С диска"));
        current.setButtonText(uiText("Use current","Текущий звук"));
        importTone.setButtonText(uiText("Open .rift","Из .rift"));
        update.setButtonText(uiText("Update song","Обновить песню"));
        add.setButtonText(uiText("+ Add song","+ Добавить песню"));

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
            p.applyStoredProgram(song.program,true);
            p.scenes.replace({});p.dirty();
        }
        else if(!p.recall(song.tone)){report(uiText("Sound unavailable. Previous song kept.","Звук недоступен. Осталась предыдущая песня."),true);return false;}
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
        if(key==KeyPress::escapeKey){if(!canLeave())return true;if(editing)mode(false);else setVisible(false);return true;}
        if(editing||key.getModifiers().isAnyModifierKeyDown())return false;
        if(key==KeyPress::leftKey||key==KeyPress::rightKey){step(key==KeyPress::leftKey?-1:1);return true;}
        int n=key.getKeyCode()-'1';
        if(isPositiveAndBelow(n,4)){if(scenes[n].isEnabled())scenes[n].onClick();return true;}
        return false;
    }
    void resized()override{
        auto place=[&](Component& child,Box b){child.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());};
        place(bank,{203,17,134,49});place(perform,{345,17,134,49});place(discard,{726,677,209,46});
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
        title.applyFontToAllText(FontOptions(22*scale()));title.setIndents(roundToInt(12*scale()),roundToInt(10*scale()));
    }
    void paint(Graphics& g)override{
        g.fillAll(c.base);g.addTransform(AffineTransform::scale(scale()).translated(origin().x,origin().y));
        liveHeader(g);
        if(bypassed)text(g,{488,17,154,48},uiText("AMP BYPASSED","УСИЛ. ВЫКЛ"),17,Colour(0xffff8978),true,Justification::centred);
        tile(g,{22,107,326,547},c.black,c.edge);
        text(g,{41,112,212,37},uiText("SET LIST","СЕТ-ЛИСТ"),16,c.muted,true,Justification::centredLeft,.13f);
        text(g,{222,112,102,37},String(set.size())+(set.size()==1?uiText(" SONG"," ТРЕК"):uiText(" SONGS"," В СПИСКЕ")),14,c.muted,true,Justification::centredRight,.06f);
        if(!set.size())text(g,{50,330,264,42},uiText("No songs yet","Пока нет песен"),24,c.muted,true,Justification::centred);
        if(editing){
            tile(g,{373,107,562,547},c.panel,c.edge);
            text(g,{400,127,400,40},selected>=0?uiText("EDIT SONG   /   ","ПРАВКА   /   ")+number(selected+1):uiText("NEW SONG","НОВАЯ ПЕСНЯ"),20,c.accent,true,Justification::centredLeft,.08f);
            text(g,{400,254,410,32},uiText("FACTORY OR SAVED TONE","ЗАВОДСКОЙ ИЛИ СВОЙ ПРЕСЕТ"),16,c.muted,true,Justification::centredLeft,.09f);
            text(g,{400,477,508,35},sound.getSelectedId()==factory::end+1
                 ?uiText("Snapshot excludes external NAM and IR files.","В копию не входят внешние файлы NAM и IR.")
                 :uiText("Factory songs clear the four scene slots.","Заводская песня очистит все четыре сцены."),17,c.muted,false);
            g.setColour(c.edge);g.drawLine(400,519,908,519);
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
            text(g,{399,247,501,34},String(head)+(singleChannel(drawnHead)||nam?String():"    /    "+String(channels[jlimit(0,2,drawnChannel)])),24,c.accent);
            text(g,{399,287,508,39},match?uiText("Tone    /    ","Звук    /    ")+drawnPatch:uiText("Select a song to recall its sound.","Выбери песню для загрузки звука."),19,c.muted,false);
            text(g,{374,356,160,40},uiText("SCENES","СЦЕНЫ"),16,c.muted,true,Justification::centredLeft,.11f);
            if(!hasBank)
                text(g,{528,356,405,40},uiText("Use a saved tone with scenes","Выбери пресет со сценами"),17,c.muted,false,Justification::centredRight);
            else text(g,{560,356,373,40},uiText("KEYS    1    2    3    4","КЛАВИШИ    1    2    3    4"),15,c.muted,true,Justification::centredRight,.06f);
        }
        g.setColour(c.edge);g.drawLine(23,679,935,679);
        auto info=notice;
        if(info.isEmpty()){
            if(editing)info=uiText("Drop one .rift file up to 64 KB to copy its sound and scenes.",
                                    "Перетащи один файл .rift до 64 КБ, чтобы скопировать звук и сцены.");
            else if(hasBank&&set.size()&&bankChanged())info=uiText(
                "Changing songs replaces your scenes. Save them in Scenes first.",
                "Смена песни заменит сцены. Сначала сохрани их во вкладке «Сцены».");
            else if(active()+1<set.size())info=uiText("UP NEXT     /     ","ДАЛЕЕ     /     ")+set.songs()[size_t(active()+1)].title;
            else info=set.size()?uiText("End of set","Конец сет-листа"):uiText("Use Edit set to add your first song.","Открой «Править сет» для добавления песни.");
        }
        text(g,{27,686,discard.isVisible()?683.f:908.f,38},info,18,isError?Colour(0xffff8978):c.muted);
    }
};
}
