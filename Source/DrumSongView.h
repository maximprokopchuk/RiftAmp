#pragma once
#include "UiLanguage.h"
#include "DrumMidi.h"

namespace rift {
class DrumSongView final : public Component,private Timer {
    using Box=Rectangle<float>;
    using Song=DrumSong;
    static String roleText(int i){
        constexpr const char* ru[]={"Интро","Куплет","Припев","Бридж","Брейкдаун","Соло","Кода","Пауза"};
        static_assert(std::size(ru)==Song::roles);
        return uiText(Song::names[i],ru[i]);
    }
    static String fillText(int i){
        constexpr const char* ru[]={"Нет","Малый","Томы","Руки и ноги"};
        return uiText(Song::fills[i],ru[i]);
    }
    Processor& p;
    Song song;
    struct History{Song value;int index;};
    std::vector<History> undo;
    int selected=0,first=0,lit=-1,bar=-1,tempoStatus=0;
    String result;
    bool standalone=false;
    Colour base,card,edge,key,muted,ink,accent;
    enum Action { Grid,Play,Export,Close,Pattern,Arrange,Loop,Follow,Earlier,Later,Edit,Add,Copy,Remove,Undo,actions };
    std::array<TextButton,actions> buttons;
    ComboBox role,source,span,fill;
    Slider repeats,startBar,tempo;
    SliderParameterAttachment tempoLink;
    std::unique_ptr<FileChooser> chooser;
    Colour colour(int i)const{
        const Colour colours[]={Colour(0xff76cbd1),accent,Colour(0xff9aacef),Colour(0xffdaaeeb),
                                Colour(0xfff88775),Colour(0xff76dca5),Colour(0xffe6c376),muted};
        return colours[song.parts[i].role];
    }
    void style(){
        const auto& theme=p.palette();
        ink=theme.text;accent=theme.accent;
        base=theme.tint(0xff141415);card=theme.tint(0xff202022);key=theme.tint(0xff303033);
        edge=theme.tint(0xff424246);muted=theme.tint(0xffb5b4b1);
        for(int i=0;i<actions;++i){
            auto& b=buttons[i];
            b.setColour(TextButton::buttonColourId,i==Export?accent:key);
            b.setColour(TextButton::buttonOnColourId,accent);
            b.setColour(TextButton::textColourOffId,i==Export?base:ink);
            b.setColour(TextButton::textColourOnId,base);
            b.setColour(ComboBox::outlineColourId,edge);
        }
        for(auto* menu:{&role,&source,&span,&fill}){
            menu->setColour(ComboBox::backgroundColourId,base);
            menu->setColour(ComboBox::outlineColourId,edge);
            menu->setColour(ComboBox::textColourId,ink);
            menu->setColour(ComboBox::arrowColourId,accent);
        }
        for(auto* s:{&repeats,&startBar,&tempo}){
            s->setColour(Slider::textBoxTextColourId,ink);
            s->setColour(Slider::textBoxOutlineColourId,edge);
            s->setColour(Slider::textBoxBackgroundColourId,base);
            for(auto* child:s->getChildren())if(auto* b=dynamic_cast<TextButton*>(child)){
                b->setColour(TextButton::buttonColourId,key);b->setColour(TextButton::textColourOffId,ink);
            }
        }
        repaint();
    }
    void refresh(){
        selected=jlimit(0,song.count-1,selected);
        first=jlimit(0,jmax(0,song.count-8),jlimit(selected-7,selected,first));
        const auto part=song.parts[selected];
        role.setSelectedId(part.role+1,dontSendNotification);
        source.setSelectedId(part.pattern+1,dontSendNotification);
        span.setSelectedId(part.bars,dontSendNotification);
        fill.setSelectedId(part.fill+1,dontSendNotification);
        repeats.setValue(part.repeats,dontSendNotification);
        startBar.setValue(song.startBar,dontSendNotification);
        buttons[Pattern].setToggleState(!song.enabled,dontSendNotification);
        buttons[Arrange].setToggleState(song.enabled,dontSendNotification);
        buttons[Loop].setToggleState(song.loop,dontSendNotification);
        buttons[Loop].setEnabled(song.enabled);
        buttons[Follow].setToggleState(song.follow,dontSendNotification);
        buttons[Earlier].setEnabled(selected>0);
        buttons[Later].setEnabled(selected<song.count-1);
        buttons[Add].setEnabled(song.count<Song::limit);
        buttons[Copy].setEnabled(song.count<Song::limit);
        buttons[Remove].setEnabled(song.count>1);
        buttons[Undo].setEnabled(!undo.empty());
        const bool sync=song.follow;
        startBar.setEnabled(song.follow);tempo.setVisible(!sync);
        source.setEnabled(part.role!=Song::Rest);
        fill.setEnabled(part.role!=Song::Rest);
        buttons[Edit].setEnabled(part.role!=Song::Rest);
        const bool playing=p.drumPlay->get();
        buttons[Play].setButtonText(sync?(playing?uiText("Disarm","Снять"):uiText("Arm DAW","С DAW")):(playing?uiText("Stop","Стоп"):uiText("Play","Пуск")));
        buttons[Play].setToggleState(playing,dontSendNotification);
        repaint();
    }
    void timerCallback()override{
        const auto current=p.drums.song();
        bool changed=false;
        if(SongData::pack(current)!=SongData::pack(song)){song=current;undo.clear();changed=true;}
        if(accent!=p.palette().accent)style();
        const int t=p.drums.hostTempo(),now=p.drums.songSection(),beat=p.drums.songBar();
        if(t!=tempoStatus||buttons[Play].getToggleState()!=p.drumPlay->get()){tempoStatus=t;changed=true;}
        if(lit!=now||bar!=beat){
            lit=now;bar=beat;
            repaint();
        }
        if(changed)refresh();
    }
    void save(Song next,int index,bool remember=true){
        if(SongData::pack(song)!=SongData::pack(next)&&p.drums.changeSong(next)){
            if(remember){
                if(undo.size()==32)undo.erase(undo.begin());
                undo.push_back({song,selected});
            }
            song=next;selected=index;result.clear();p.dirty();
        }
        refresh();
    }
    void edit(){
        auto next=song;
        auto& part=next.parts[selected];
        part.role=role.getSelectedId()-1;
        part.pattern=source.getSelectedId()-1;
        part.bars=span.getSelectedId();part.fill=fill.getSelectedId()-1;
        part.repeats=int(repeats.getValue());next.startBar=int(startBar.getValue());
        save(next,selected);
    }
    void choose(){
        const auto home=File::getSpecialLocation(File::userMusicDirectory);
        chooser=std::make_unique<FileChooser>(uiText("Export General MIDI drums","Экспорт ударных в General MIDI"),home.getChildFile("RIFT drums.mid"),"*.mid");
        chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|
                             FileBrowserComponent::warnAboutOverwriting,
            [self=Component::SafePointer<DrumSongView>(this)](const FileChooser& fc){
                if(!self)return;
                auto dest=fc.getResult();
                if(dest==File{})return;
                if(!dest.hasFileExtension("mid")){
                    dest=dest.withFileExtension("mid");
                    if(dest.exists()){self->result=uiText("Choose an unused .mid name.","Выбери другое имя файла .mid.");self->repaint();return;}
                }
                const auto bpm=self->song.follow&&self->tempoStatus>0?self->tempoStatus*.001:double(self->p.bpm->get());
                self->result=DrumMidi::save(dest,self->p.drums,self->p.beat->getIndex(),bpm)
                    ?uiText("Saved  /  ","Сохранено  /  ")+dest.getFileName():uiText("Export failed. Try another location.","Ошибка экспорта. Выбери другую папку.");
                self->repaint();
            });
    }
    void press(int id){
        auto next=song;
        int target=selected;
        switch(id){
            case Grid: if(showGrid)showGrid();return;
            case Close: if(getParentComponent())getParentComponent()->setVisible(false);return;
            case Play:
                p.drumPlay->beginChangeGesture();*p.drumPlay=!p.drumPlay->get();p.drumPlay->endChangeGesture();
                refresh();return;
            case Pattern:next.enabled=false;break;
            case Arrange:next.enabled=true;break;
            case Loop:next.loop=!song.loop;break;
            case Follow:if(standalone)return;next.follow=!song.follow;break;
            case Export:choose();return;
            case Earlier:case Later:
                target+=id==Earlier?-1:1;
                if(!isPositiveAndBelow(target,song.count))return;
                std::swap(next.parts[selected],next.parts[target]);break;
            case Edit:
                p.beat->beginChangeGesture();*p.beat=song.parts[selected].pattern;p.beat->endChangeGesture();
                if(showGrid)showGrid();
                return;
            case Add:case Copy:{
                auto part=id==Copy?song.parts[selected]:Song::Part{Song::Verse,p.beat->getIndex(),2,1,0};
                if(!next.insert(++target,part))return;
                break;
            }
            case Remove:if(!next.remove(selected))return;break;
            case Undo:
                if(!undo.empty()){
                    auto item=undo.back();undo.pop_back();save(item.value,item.index,false);
                }
                return;
            default:return;
        }
        save(next,target);
    }
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey)press(Close);
        else if(k==KeyPress::spaceKey)press(Play);
        else if(k.getModifiers().isCommandDown()&&k.getKeyCode()=='Z')press(Undo);
        else if(k==KeyPress::upKey||k==KeyPress::downKey){
            selected+=k==KeyPress::upKey?-1:1;refresh();
        }else return false;
        return true;
    }
    void mouseDown(const MouseEvent& e)override{
        if(e.x>23&&e.x<634&&e.y>=282&&e.y<650){
            const int i=first+(e.y-282)/46;
            if(i<song.count){selected=i;refresh();}
        }
        if(e.y>=184&&e.y<=220&&e.x>=24&&e.x<966){
            const auto part=song.locate((e.x-24)*song.steps()/942);
            if(part.section>=0){selected=part.section;refresh();}
        }
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d)override{
        if(e.x<636&&d.deltaY!=0){selected+=d.deltaY<0?1:-1;refresh();}
    }
    static void label(Graphics& g,Box b,const String& s,float h,Colour c,int align=Justification::centredLeft,bool bold=true){
        g.setColour(c);g.setFont(FontOptions(h,bold?Font::bold:Font::plain));
        g.drawFittedText(s,b.toNearestInt(),Justification(align),1,.8f);
    }
    void paint(Graphics& g)override{
        g.fillAll(base);
        const int centre=Justification::centred,right=Justification::centredRight;
        auto panel=[&](Box b,Colour colour,float radius=7){g.setColour(colour);g.fillRoundedRectangle(b,radius);};
        panel({0,0,990,78},card,0);
        label(g,{24,11,266,34},uiText("Song arranger","Песня"),28,ink);
        label(g,{25,45,280,22},uiText("DRUM STUDIO    /    4/4","БАРАБАНЫ    /    4/4"),14,accent);
        label(g,{438,17,50,42},"BPM",15,muted);
        if(song.follow)label(g,{485,17,117,42},tempoStatus>0?String(tempoStatus*.001,2):String("--"),20,accent,centre);
        if(!standalone)label(g,{560,92,139,36},uiText("DAW start bar","Такт старта DAW"),16,song.follow?ink:muted);
        else label(g,{392,92,574,36},uiText("Pattern repeats two bars. Song plays the sections below.","Ритм повторяет два такта. Песня играет части по порядку."),16,muted,right,false);
        label(g,{24,143,510,32},uiText("Sections   ","Частей   ")+String(song.count)+uiText("    /    Bars   ","    /    Тактов   ")+String(song.steps()/16),18,ink);
        String status=song.enabled?uiText("Playing song","Звучит песня"):uiText("Pattern  /  ","Ритм  /  ")+String(grooves[p.beat->getIndex()].name);
        if(song.enabled&&bar<0)status=uiText("Song","Песня");
        if(song.follow){
            if(tempoStatus<=0)status=tempoStatus<0?uiText("Waiting for host BPM and PPQ","Ожидание темпа и позиции DAW"):uiText("Turn off Follow DAW for local play","Для ручного запуска отключи «Темп DAW»");
            else status=!p.drumPlay->get()?uiText("Arm to follow DAW","Нажми «С DAW» для запуска"):bar>=0?uiText("DAW  /  Playing","DAW  /  Играет"):uiText("DAW  /  Armed","DAW  /  Готово");
        }
        if(bar>=0)status+=uiText("    /    Bar ","    /    Такт ")+String(bar+1);
        label(g,{537,143,429,32},status,16,accent,right);
        for(int i=0;i<song.count;++i){
            const auto x=24.f+942.f*song.steps(i)/song.steps();
            const auto w=942.f*song.parts[i].steps()/song.steps();
            Box track{x,184,w,36};
            panel(track.reduced(1,0),colour(i).withAlpha(i==selected?.96f:.31f),4);
            if(w>30)label(g,track.reduced(3),w>61?roleText(song.parts[i].role):String(i+1),15,
                          i==selected?base:ink,centre);
        }
        if(song.enabled&&bar>=0){
            float x=24.f+942.f*bar/song.steps()*16.f;panel({x,180,3,44},ink,1);
        }
        label(g,{25,228,580,22},uiText("Select a section to edit it. Fills play on the last repeat.","Выбери часть для правки. Сбивка звучит в последнем повторе."),15,muted,Justification::centredLeft,false);
        static constexpr const char* rh[]={"ТАКТЫ","ЧАСТЬ","РИТМ","ПОВТОР","СБИВКА"};
        const char* headers[]={"BARS","SECTION","PATTERN","REPEAT","FILL"};
        const int xs[]={40,118,249,409,491,628};
        for(int i=0;i<5;++i)label(g,{float(xs[i]),253,float(xs[i+1]-xs[i]),28},uiText(headers[i],rh[i]),13.5f,muted);
        for(int i=first;i<jmin(song.count,first+8);++i){
            const auto part=song.parts[i];
            const float y=282.f+(i-first)*46;
            const auto tint=colour(i);
            panel({24,y,610,42},i==selected?tint.interpolatedWith(base,.78f):card);
            panel({24,y,5,42},tint,2);
            if(i==selected){g.setColour(tint);g.drawRoundedRectangle({24,y,610,42},6,1);}
            String range=String(song.steps(i)/16+1);
            if(part.steps()>16)range+=" - "+String(song.steps(i+1)/16);
            const String fields[]={range,roleText(part.role),part.role==Song::Rest?"-":grooves[part.pattern].name,
                String(part.bars)+"  x  "+String(part.repeats),part.role==Song::Rest?"-":fillText(part.fill)};
            for(int j=0;j<5;++j)label(g,{float(xs[j]),y,float(xs[j+1]-xs[j]-4),42},fields[j],16.5f,
                j==1?tint:j==0?muted:ink);
            if(lit==i)panel({618,y+17,8,8},ink,4);
        }
        panel({650,251,316,413},card);
        label(g,{670,265,280,32},uiText("Section ","Часть ")+String(selected+1)+uiText(" of "," из ")+String(song.count),21,colour(selected));
        static constexpr const char* rt[]={"Роль","Ритм","Тактов","Повторы","Сбивка"};
        const char* tags[]={"Role","Pattern","Bars per pass","Repeats","Final fill"};
        for(int i=0;i<5;++i)label(g,{670,306.f+48*i,110,36},uiText(tags[i],rt[i]),15,muted);
        label(g,{24,717,942,32},result.isNotEmpty()?result:
              song.enabled?uiText("Export includes one pass through the song on GM channel 10. Muted notes are omitted.","Экспорт сохранит один проход песни на канале GM 10. Заглушённые ряды пропускаются."):
                           uiText("Pattern mode plays and exports the selected two bars. Choose Song for the full arrangement.","Режим «Ритм» проигрывает и экспортирует два такта. Для всей партии выбери «Песня»."),
              15.5f,result.isNotEmpty()?accent:muted,Justification::centredLeft,false);
        label(g,{650,674,316,35},song.parts[selected].role==Song::Ending?uiText("Ending hits on beat 4.","Концовка на 4-й доле."):
              song.parts[selected].role==Song::Rest?uiText("Rest leaves space in the song.","Пауза оставляет пустые такты."):uiText("Edits use the shared drum grid.","Правки меняют общую сетку."),
              15,muted,centre,false);
    }
public:
    std::function<void()> showGrid;
    explicit DrumSongView(Processor& proc):p(proc),tempoLink(*p.bpm,tempo){
        setComponentID("drumSong");setSize(990,768);setOpaque(true);setWantsKeyboardFocus(true);
        auto button=[&](int i,const char* name,int x,int y,int width){
            auto& b=buttons[i];b.setButtonText(name);b.setTitle(name);b.setComponentID("song"+String(name).removeCharacters(" "));
            b.onClick=[this,i]{press(i);};b.setMouseCursor(MouseCursor::PointingHandCursor);
            addAndMakeVisible(b);b.setBounds(x,y,width,36);
        };
        button(Grid,"Drum grid",280,21,130);button(Play,"Play",615,21,95);
        button(Export,"Export MIDI",723,21,148);button(Close,"Close",883,21,83);
        button(Pattern,"Pattern",24,92,108);button(Arrange,"Song",139,92,94);
        button(Loop,"Loop song",251,92,119);button(Follow,"Follow DAW",385,92,143);
        button(Earlier,"Move up",670,555,133);button(Later,"Move down",811,555,135);
        button(Edit,"Edit pattern notes",670,607,276);
        button(Add,"Add section",24,670,150);button(Copy,"Duplicate",183,670,143);
        button(Remove,"Remove",335,670,146);button(Undo,"Undo",490,670,144);
        for(int i=0;i<Song::roles;++i)role.addItem(Song::names[i],i+1);
        for(int i=0;i<numGrooves;++i)source.addItem(grooves[i].name,i+1);
        for(int i=0;i<4;++i)fill.addItem(Song::fills[i],i+1);
        span.addItem("1 bar",1);span.addItem("2 bars",2);
        auto menu=[&](ComboBox& b,const char* title,int y){
            b.setTitle(title);b.setComponentID(title);b.setBounds(781,y,165,36);
            b.onChange=[this]{edit();};addAndMakeVisible(b);
        };
        menu(role,"Section role",306);menu(source,"Section pattern",354);
        menu(span,"Section bars",402);menu(fill,"Section fill",498);
        auto numeric=[&](Slider& s,const char* name,int x,int y,int w,int limit){
            s.setTitle(name);s.setComponentID(name);s.setSliderStyle(Slider::IncDecButtons);
            s.setIncDecButtonsMode(Slider::incDecButtonsDraggable_AutoDirection);
            s.setTextBoxStyle(Slider::TextBoxLeft,false,54,34);
            s.setBounds(x,y,w,36);addAndMakeVisible(s);
            if(limit){s.setRange(1,limit,1);s.onValueChange=[this]{edit();};}
        };
        numeric(repeats,"Section repeats",781,450,165,16);
        numeric(startBar,"DAW start",701,92,122,999);
        numeric(tempo,"Song tempo",485,21,117,0);
        style();refresh();
    }
    void setStandalone(bool local){
        standalone=local;
        buttons[Follow].setVisible(!local);startBar.setVisible(!local);
    }
    void start(){
        for(int i=0;i<Song::roles;++i)role.changeItemText(i+1,roleText(i));
        for(int i=0;i<4;++i)fill.changeItemText(i+1,fillText(i));
        span.changeItemText(1,uiText("1 bar","1 такт"));
        span.changeItemText(2,uiText("2 bars","2 такта"));
        constexpr const char* ru[]={"Сетка","Пуск","Экспорт MIDI","Закрыть","Ритм","Песня","По кругу","Темп DAW",
                                   "Вверх","Вниз","Изменить рисунок","Добавить","Копия","Удалить","Отменить"};
        for(int i=0;i<actions;i++)buttons[i].setButtonText(uiText(buttons[i].getTitle().toRawUTF8(),ru[i]));
        timerCallback();refresh();startTimerHz(20);if(isShowing())grabKeyboardFocus();}
    void stop(){stopTimer();}
};
}
