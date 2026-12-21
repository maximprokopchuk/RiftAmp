#pragma once
#include "UiLanguage.h"
#include "Drums.h"
#include "Theme.h"
#include "DrumSongView.h"

namespace rift {
// Included after Processor, like PracticeBar. All editing stays on the message thread.
class DrumView final : public Component {
    using Phrase=DrumPhrase;
    using Box=Rectangle<float>;
    struct ColoursForKit {
        Colour bg,plate,button,key,edge,ink,muted,hot;
        void apply(const Theme& theme){
            bg=theme.tint(0xff141415);plate=theme.tint(0xff1d1d1e);
            button=theme.tint(0xff2b2b2c);key=theme.tint(0xff343436);
            edge=theme.tint(0xff414143);ink=theme.text;
            muted=theme.tint(0xffb3b0ae);hot=theme.accent;
        }
        Colour voice(int row)const{
            if(row<=Phrase::Snare)return hot;
            if(row<=Phrase::Floor)return hot.interpolatedWith(ink,.52f);
            if(row<=Phrase::Open)return Colour(0xff79d3b1);
            if(row<=Phrase::Bell)return Colour(0xff82bce9);
            if(row<=Phrase::China)return Colour(0xffbbabf7);
            return Colour(0xffc7c8ca);
        }
    };
    static void text(Graphics& g,Box b,String s,float height,Colour c,int align=Justification::centred,
                     bool bold=true,float space=0.f){
        g.setColour(c);
        g.setFont(Font(FontOptions(height,bold?Font::bold:Font::plain)).withExtraKerningFactor(space));
        g.drawFittedText(s,b.toNearestInt(),Justification(align),1,.83f);
    }
    static void box(Graphics& g,Box b,Colour c,float radius=6){
        g.setColour(c);g.fillRoundedRectangle(b,radius);
    }
    static void frame(Graphics& g,Box b,Colour c,float radius=6){
        g.setColour(c);g.drawRoundedRectangle(b.reduced(.5f),radius,1);
    }
    enum ID { Transport, Close, Variation, Breakdown, DoubleKick, Fill, Copy, Clear, Undo, Reset,
              Ghost, Normal, Accent, Erase, Live, Flat, SongPage, numButtons };
    class Action final : public TextButton {
    public:
        int id=0;
        const ColoursForKit* theme=nullptr;
        void paintButton(Graphics& g,bool hovered,bool pressed)override{
            const auto& c=*theme;
            auto b=getLocalBounds().toFloat();
            const bool solid=id==Transport||getToggleState();
            auto fg=solid?c.bg:c.ink,bg=solid?c.hot:c.button;
            if(pressed||hovered)bg=bg.interpolatedWith(solid?c.ink:c.hot,pressed?.32f:.16f);
            if(!isEnabled())fg=fg.withAlpha(.38f);
            box(g,b,bg);
            frame(g,b,hasKeyboardFocus(false)?c.ink:solid||hovered?c.hot:c.edge);
            if(id==Close){
                auto p=b.getCentre();
                g.setColour(fg);
                for(float d:{-8.f,8.f})g.drawLine(p.x-8,p.y+d,p.x+8,p.y-d,2.f);
                return;
            }
            if(id==Transport){
                auto y=b.getCentreY();
                g.setColour(fg);
                if(getToggleState())g.fillRoundedRectangle(14,y-6,12,12,1.8f);
                else{Path p;p.addTriangle(15,y-8,15,y+8,27,y);g.fillPath(p);}
                b.removeFromLeft(21);
            }else if(id>=Ghost && id<=Accent){
                auto x=12.f,y=b.getCentreY();
                if(id==Ghost)frame(g,{x,y-6,12,12},fg,3);
                else box(g,{x,y-6,12,12},fg,3);
                if(id==Accent)box(g,{x+2,y-4,8,2},bg,1);
                b.removeFromLeft(18);
            }
            DrumView::text(g,b,getButtonText(),id==Transport?17.f:15.5f,fg);
        }
    };
    class Control final : public Slider {
    public:
        const ColoursForKit* palette=nullptr;
        int channel=-1;
        String hostValue;
        void paint(Graphics& g)override{
            const auto& c=*palette;
            auto b=getLocalBounds().toFloat();
            const bool compact=channel<0;
            const auto colour=compact?c.hot:channel<=DrumMix::Snare?c.voice(channel)
                :channel==DrumMix::Toms?c.voice(Phrase::Rack):channel==DrumMix::Metal?c.voice(Phrase::Ride):c.hot;
            const float ratio=float(valueToProportionOfLength(getValue()));
            box(g,b,compact?c.button:c.plate);
            frame(g,b,isMouseOverOrDragging()||hasKeyboardFocus(false)?colour:c.edge);
            auto caption=b.reduced(11,5);
            if(compact){
                text(g,caption,getTitle(),13.5f,c.muted,Justification::centredLeft);
                text(g,caption,hostValue.isEmpty()?String(int(getValue()))+getTextValueSuffix():hostValue,19,c.ink,Justification::centredRight);
                if(hostValue.isEmpty())box(g,{10,b.getHeight()-5,(b.getWidth()-20)*ratio,2},colour,1);
            }else{
                text(g,caption.removeFromTop(25),getTitle(),16,c.ink);
                text(g,caption.removeFromTop(28),String(int(getValue()))+"%",21,colour);
                const auto track=caption.withHeight(5).translated(0,12);
                box(g,track,c.key,2);
                box(g,track.withWidth(track.getWidth()*ratio),colour,2);
                const auto x=track.getX()+ratio*track.getWidth();
                box(g,{x-3,track.getY()-5,6,15},c.ink,2);
            }
        }
        void setup(const ColoursForKit& c,const char* name,int index=-1){
            channel=index;palette=&c;setTitle(name);setComponentID(name);
            setSliderStyle(RotaryHorizontalVerticalDrag);
            setTextBoxStyle(NoTextBox,false,0,0);
            setMouseDragSensitivity(index<0?210:140);
            if(index>=0){
                setRange(0,DrumMix::limit(index),1);
                setDoubleClickReturnValue(true,DrumMix{}.value[index]);
            }
        }
    };

    class Surface final : public Component,private Timer {
        Processor& p;
        ColoursForKit c;
        int pattern=-1,position=-1,hoverLane=-1,hoverStep=-1,strength=2,dragLane=-1,lastStep=-1,brush=0;
        std::array<int,4> cycles{};
        bool strokeStarted=false;
        Phrase grid;
        std::vector<Phrase> history;
        DrumMix mix;
        std::array<Action,numButtons> buttons;
        ComboBox selector;
        Control bpm,volume;
        std::array<Control,DrumMix::size> controls;
        SliderParameterAttachment bpmLink,volumeLink;
        static constexpr float left=158,top=185,cell=25.25f,row=29;
        static constexpr const char* names[]={"Kick","Snare","Rack tom","Floor tom","Closed hat","Open hat",
                                                "Ride","Bell","Crash","China","Click"};
        static constexpr const char* laneRu[]={"Бочка","Малый","Верх. том","Нап. том","Закр. хэт","Откр. хэт",
                                               "Райд","Купол","Крэш","Чайна","Клик"};
        static constexpr const char* tools[]={"Variation","Breakdown","Double kick","Fill"};
        void setTheme(){
            c.apply(p.palette());
            selector.setColour(ComboBox::backgroundColourId,c.button);
            selector.setColour(ComboBox::outlineColourId,c.edge);
            selector.setColour(ComboBox::textColourId,c.ink);
            selector.setColour(ComboBox::arrowColourId,c.hot);
            selector.setColour(PopupMenu::backgroundColourId,c.plate);
            selector.setColour(PopupMenu::textColourId,c.ink);
            selector.setColour(PopupMenu::highlightedBackgroundColourId,c.hot);
            selector.setColour(PopupMenu::highlightedTextColourId,c.bg);
            repaint();
        }
        void readMix(){
            mix=p.drums.mixer();
            for(int i=0;i<DrumMix::size;++i)controls[i].setValue(mix.value[i],dontSendNotification);
            buttons[Live].setToggleState(mix.pack()==DrumMix::live().pack(),dontSendNotification);
            buttons[Flat].setToggleState(mix.pack()==DrumMix{}.pack(),dontSendNotification);
        }
        void saveMix(DrumMix m){
            if(m.pack()!=mix.pack()){p.drums.setMixer(m);readMix();p.dirty();}
        }
        void refresh(){
            const int now=p.beat->getIndex();
            const auto incoming=p.drums.phrase(now);
            if(pattern!=now||grid!=incoming){
                dragLane=-1;history.clear();cycles={};pattern=now;grid=incoming;
                selector.setSelectedId(now+1,dontSendNotification);
                updateTools();repaint();
            }
            if(mix.pack()!=p.drums.mixer().pack())readMix();
            const int pos=p.drumStep.load();
            if(position!=pos){position=pos;repaint(16,144,958,366);}
            const bool playing=p.drumPlay->get();
            const auto song=p.drums.song();
            const auto hostTempo=p.drums.hostTempo();
            const String value=song.follow?(hostTempo>0?String(hostTempo*.001,2):uiText("No DAW","Нет DAW")):String();
            if(value!=bpm.hostValue){
                bpm.setEnabled(!song.follow);bpm.hostValue=value;bpm.repaint();
            }
            buttons[SongPage].setToggleState(song.enabled,dontSendNotification);
            const String caption=song.follow?(playing?uiText("Disarm","Снять"):uiText("Arm","Готов")):(playing?uiText("STOP","СТОП"):uiText("PLAY","ПУСК"));
            if(playing!=buttons[Transport].getToggleState()||buttons[Transport].getButtonText()!=caption){
                buttons[Transport].setToggleState(playing,dontSendNotification);
                buttons[Transport].setButtonText(caption);
            }
            if(c.hot!=p.palette().accent)setTheme();
        }
        void timerCallback()override{refresh();}
        void updateTools(){
            static constexpr const char* ruTools[]={"Вариант","Брейкдаун","Две бочки","Сбивка"};
            for(int i=0;i<4;++i)
                buttons[Variation+i].setButtonText(uiText(tools[i],ruTools[i])+(cycles[i]?"  "+String(cycles[i]):""));
            buttons[Undo].setEnabled(!history.empty());
            buttons[Reset].setEnabled(grid!=Drums::factory(pattern));
            buttons[Erase].setToggleState(strength==0,dontSendNotification);
            for(int i=1;i<=3;++i)buttons[Ghost+i-1].setToggleState(strength==i,dontSendNotification);
        }
        void save(const Phrase& next,bool remember=true){
            if(next==grid)return;
            if(remember){
                if(history.size()>=24)history.erase(history.begin());
                history.push_back(grid);
            }
            grid=next;
            p.drums.change(pattern,grid);
            updateTools();repaint();p.dirty();
        }
        void action(int id){
            refresh();
            if(id==SongPage){if(showSong)showSong();return;}
            if(id==Close){getParentComponent()->setVisible(false);return;}
            if(id==Transport){
                p.drumPlay->beginChangeGesture();*p.drumPlay=!p.drumPlay->get();p.drumPlay->endChangeGesture();
                refresh();return;
            }
            if(id==Live||id==Flat){saveMix(id==Live?DrumMix::live():DrumMix{});return;}
            if(id>=Ghost && id<=Erase){strength=id==Erase?0:id-Ghost+1;updateTools();return;}
            if(id==Undo){
                if(!history.empty()){
                    auto previous=history.back();history.pop_back();cycles={};save(previous,false);
                }
                return;
            }
            auto next=grid;
            if(id==Reset){cycles={};next=Drums::factory(pattern);}
            else{
                int variant=0;
                if(id<=Fill){
                    auto& cycle=cycles[id-Variation];
                    variant=cycle%3;cycle=variant+1;
                    if(id==Breakdown){cycles={};cycles[Breakdown-Variation]=variant+1;}
                }else cycles={};
                next.apply(Phrase::Tool(id-Variation),variant);
            }
            save(next);updateTools();
        }
        static int stepAt(float x){return x>=left&&x<left+32*cell?int((x-left)/cell):-1;}
        static int laneAt(float y){return y>=top&&y<top+Phrase::lanes*row?int((y-top)/row):-1;}
        void hover(int lane,int step){
            if(lane==hoverLane && step==hoverStep)return;
            hoverLane=lane;hoverStep=step;
            setMouseCursor(lane>=0?MouseCursor::PointingHandCursor:MouseCursor::NormalCursor);
            repaint();
        }
        void strokeTo(int step){
            if(dragLane<0 || step<0 || lastStep==step)return;
            auto next=grid;
            const int first=lastStep<0?step:lastStep;
            for(int i=jmin(first,step);i<=jmax(first,step);++i)next.set(dragLane,i,brush);
            lastStep=step;
            if(next!=grid){save(next,!strokeStarted);strokeStarted=true;}
        }
        void mouseDown(const MouseEvent& e)override{
            refresh();
            const int lane=laneAt(e.position.y),pad=stepAt(e.position.x);
            if(lane<0)return;
            if(pad<0){
                if(e.position.x>=24 && e.position.x<left){
                    auto next=grid;next.muted^=1u<<lane;save(next);
                }
                return;
            }
            dragLane=lane;lastStep=-1;strokeStarted=false;
            const int value=e.mods.isShiftDown()?3:e.mods.isPopupMenu()?1:strength;
            const int old=grid.get(lane,pad);
            brush=old==value?0:value;
            strokeTo(pad);
        }
        void mouseDrag(const MouseEvent& e)override{
            if(dragLane<0)return;
            int i=std::clamp(int((e.position.x-left)/cell),0,31);
            hover(dragLane,i);strokeTo(i);
        }
        void mouseUp(const MouseEvent&)override{dragLane=-1;}
        void mouseMove(const MouseEvent& e)override{hover(laneAt(e.position.y),stepAt(e.position.x));}
        void mouseExit(const MouseEvent&)override{hover(-1,-1);}
        bool keyPressed(const KeyPress& key)override{
            if(key==KeyPress::escapeKey)action(Close);
            else if(key==KeyPress::spaceKey)action(Transport);
            else if(key.getModifiers().isCommandDown() && key.getKeyCode()=='Z')action(Undo);
            else return false;
            return true;
        }
        void icon(Graphics& g,int lane,float x,float y,Colour colour)const{
            g.setColour(colour);
            if(lane==Phrase::Kick){
                g.drawEllipse(x-8,y-8,16,16,1.6f);g.drawEllipse(x-5,y-5,10,10,1.2f);
                g.fillEllipse(x+1,y+1,3,3);
            }else if(lane<=Phrase::Floor){
                g.drawRoundedRectangle(x-8,y-5,16,10,2,1.5f);
                g.drawHorizontalLine(int(y-2),x-8,x+8);
                for(int i:{-5,0,5})g.drawLine(x+i,y-4,x+i,y+4,1.3f);
                if(lane==Phrase::Floor)for(int i:{-1,1})g.drawLine(x+7*i,y+4,x+8*i,y+8,1.5f);
            }else if(lane==Phrase::Click){
                Path m;m.startNewSubPath(x-6,y+7);m.lineTo(x-3,y-7);m.lineTo(x+2,y-7);m.lineTo(x+6,y+7);m.closeSubPath();
                m.startNewSubPath(x,y+5);m.lineTo(x+8,y-7);
                g.strokePath(m,PathStrokeType(1.6f));g.fillEllipse(x+3,y-4,4,4);
            }else{
                const bool hat=lane<=Phrase::Open;
                g.drawLine(x,y-7,x,y+7,1.4f);
                g.drawLine(x-4,y+7,x+4,y+7,1.3f);
                Path cymbal;
                cymbal.startNewSubPath(x-9,y-1);cymbal.lineTo(x-3,y-3);
                cymbal.quadraticTo(x,y-8,x+3,y-3);cymbal.lineTo(x+9,y-1);
                if(lane==Phrase::China){cymbal.lineTo(x+11,y-4);}
                g.strokePath(cymbal,PathStrokeType(1.7f));
                if(hat)g.drawLine(x-9,y+(lane==Phrase::Open?3:1),x+9,y+(lane==Phrase::Open?3:1),1.5f);
                if(lane==Phrase::Bell)g.fillEllipse(x-3,y-6,6,5);
            }
        }
        void pads(Graphics& g)const{
            for(int i=0;i<32;++i){
                const bool now=position==i;
                const float x=left+cell*i;
                if(now)box(g,{x,162,cell,top+row*Phrase::lanes-162},c.hot.withAlpha(.25f),4);
                const char* sub[]={"","e","+","a"};
                text(g,{x,160,cell,24},i%4?String(sub[i%4]):String(1+i/4%4),i%4?14.f:17.f,
                     now?c.hot:i%4?c.muted:c.ink);
                if(i==16){g.setColour(c.hot.withAlpha(.7f));g.drawVerticalLine(int(x),145,top+row*Phrase::lanes);}
            }
            for(int r=0;r<Phrase::lanes;++r){
                const float y=top+r*row;
                const bool muted=(grid.muted&(1u<<r))!=0;
                const auto tint=c.voice(r);
                if(hoverLane==r)box(g,{23,y,942,row},tint.withAlpha(.07f));
                icon(g,r,36,y+row*.5f,muted?c.muted:tint);
                text(g,{54,y,81,row},uiText(names[r],laneRu[r]),15.5f,muted?c.muted:c.ink,Justification::centredLeft);
                box(g,{134,y+5,18,19},muted?tint:c.button,4);
                text(g,{134,y+5,18,19},"M",12,muted?c.bg:c.muted);
                for(int i=0;i<32;++i){
                    const float x=left+cell*i;
                    const Box b=Box(x,y,cell,row).reduced(i%4==0||i%4==3?2.45f:1.55f,3.2f);
                    const int value=grid.get(r,i);
                    Colour fill=((i/4)%2?c.button:c.key);
                    if(value)fill=fill.interpolatedWith(tint,value==1?.18f:value==2?.78f:1.f);
                    if(position==i)fill=fill.interpolatedWith(value?Colours::white:c.hot,value?.32f:.35f);
                    if(muted)fill=fill.interpolatedWith(c.bg,.65f);
                    box(g,b,fill,3.2f);
                    if(value==3)box(g,{b.getX()+4,b.getY()+4,b.getWidth()-8,2.4f},c.bg.withAlpha(.74f),1);
                    if(value==1&&!muted)frame(g,b,tint,3);
                    if(i==hoverStep && hoverLane==r)frame(g,b.expanded(1),c.ink,4);
                }
            }
        }
        void paint(Graphics& g)override{
            g.fillAll(c.bg);
            box(g,{0,0,990,83},c.plate,0);
            for(int i=0;i<9;++i)box(g,{25+12.f*(i%3),26+12.f*(i/3),9,9},
                (0x155&(1u<<i))?c.hot:c.hot.withAlpha(.32f),2);
            text(g,{72,14,180,31},uiText("Drum Studio","Барабаны"),26.5f,c.ink,Justification::centredLeft);
            text(g,{73,46,175,21},p.drums.edited(pattern)?uiText("CUSTOM PATTERN","СВОЙ РИСУНОК"):uiText("FACTORY PATTERN","ЗАВОДСКОЙ"),12.5f,
                 c.hot,Justification::centredLeft,true,.10f);
            g.setColour(c.edge);g.drawHorizontalLine(83,0,990);
            text(g,{25,140,130,43},"4/4    |    1/16",16,c.muted,Justification::centredLeft);
            for(int i=0;i<2;++i){
                const float x=left+i*16*cell;
                text(g,{x+4,139,51,24},uiText("BAR ","ТАКТ ")+String(i+1),13,c.hot,Justification::centredLeft,true,.07f);
                g.setColour(c.edge);g.drawHorizontalLine(151,x+58,x+16*cell-7);
            }
            pads(g);
            text(g,{25,517,130,35},uiText("VELOCITY","ДИНАМИКА"),13,c.muted,Justification::centredLeft,true,.09f);
            text(g,{575,517,389,35},uiText("Drag to paint.  M mutes a row.","Тяни для ввода. M заглушает ряд."),16,c.muted,
                Justification::centredRight,false);
            g.setColour(c.edge);g.drawHorizontalLine(569,24,966);
            text(g,{25,581,234,34},uiText("Acoustic kit","Установка"),23,c.ink,Justification::centredLeft);
            text(g,{179,581,440,34},uiText("Shared across patterns","Общая для всех партий"),15,c.muted,Justification::centredLeft,false);
            String help=uiText("Click a lit pad with the same velocity to erase it.  Shift adds accents.  Right-click adds ghost notes.","Повторный клик стирает удар. Shift добавляет акцент, правая кнопка ставит тихий удар.");
            if(buttons[Variation].isMouseOver())help=uiText("Variation replaces bar 2 with one of three grooves. Press again to cycle.","Выбери один из трёх ритмов для второго такта повторными нажатиями.");
            if(buttons[Breakdown].isMouseOver())help=uiText("Breakdown replaces both bars. Press again to choose a different half-time pattern.","Замени оба такта. Нажми ещё раз для другого брейкдауна.");
            if(buttons[DoubleKick].isMouseOver())help=uiText("Double kick cycles through sixteenths, gallops and bursts. Both feet alternate.","Шестнадцатые, галоп и короткие серии. Ноги чередуются.");
            if(buttons[Fill].isMouseOver())help=uiText("Fill replaces the last two beats with a snare roll, tom run or hand and foot pattern.","Сбивка на две доли. Выбери дробь на малом, томы или рисунок с бочкой.");
            if(buttons[Reset].isMouseOver())help=uiText("Restore the original notes and mutes for this pattern. The acoustic kit stays unchanged.","Верни исходные ноты и заглушённые ряды. Настройки установки сохранятся.");
            if(buttons[Live].isMouseOver())help=uiText("Live kit adds punch, room reflections and slight timing, pitch and velocity differences.","Добавь атаку, отражения комнаты и небольшие вариации времени, высоты и силы удара.");
            if(buttons[Flat].isMouseOver())help=uiText("Restore the original drum sound. Keep all your pattern edits.","Верни исходный звук барабанов. Изменения ритма сохранятся.");
            for(int i=0;i<DrumMix::size;++i)if(controls[i].isMouseOverOrDragging()){
                const char* tip=i==DrumMix::Human?"Humanize varies timing, pitch and strength within each step.":
                  i==DrumMix::Punch?"Punch brings out the attack of the kick, snare and toms.":
                  i==DrumMix::Room?"Room adds damped stereo reflections to the kit.":"Adjust the level of this drum group.";
                const char* tipRu=i==DrumMix::Human?"Небольшие различия во времени, высоте и силе ударов.":
                  i==DrumMix::Punch?"Подчёркивает атаку бочки, малого и томов.":
                  i==DrumMix::Room?"Добавляет короткие стереоотражения комнаты.":"Громкость этой группы барабанов.";
                help=uiText(tip,tipRu)+uiText("  Double-click to reset.","  Двойной щелчок для сброса.");
            }
            text(g,{25,720,940,38},help,15.5f,c.muted,Justification::centredLeft,false);
        }
    public:
        explicit Surface(Processor& processor):p(processor),bpmLink(*p.bpm,bpm),volumeLink(*p.kitVolume,volume){
            setSize(990,768);setOpaque(true);setWantsKeyboardFocus(true);
            setComponentID("drumGrid");
            auto place=[&](Component& target,int x,int y,int w,int h){
                addAndMakeVisible(target);target.setBounds(x,y,w,h);
            };
            auto button=[&](int i,const char* name,int x,int y,int w,int h){
                auto& b=buttons[i];
                b.id=i;b.theme=&c;b.setButtonText(name);b.setTitle(name);
                b.setComponentID("drum"+String(name).removeCharacters(" "));
                b.setMouseCursor(MouseCursor::PointingHandCursor);
                b.onClick=[this,i]{action(i);};
                b.onStateChange=[this]{repaint(20,720,950,42);};
                place(b,x,y,w,h);
            };
            button(Transport,"PLAY",473,20,101,43);
            button(Close,"Close",923,20,43,43);
            selector.setTitle("Pattern");selector.setComponentID("drumPattern");
            for(int i=0;i<numGrooves;++i)selector.addItem(grooves[i].name,i+1);
            selector.onChange=[this]{
                int id=selector.getSelectedId()-1;
                if(id<0||id==p.beat->getIndex())return;
                p.beat->beginChangeGesture();*p.beat=id;p.beat->endChangeGesture();
                refresh();
            };
            place(selector,247,20,214,43);
            bpm.setup(c,"BPM");volume.setup(c,"Level");
            volume.setTextValueSuffix("%");bpm.setDoubleClickReturnValue(true,120);volume.setDoubleClickReturnValue(true,38);
            place(bpm,589,20,145,43);place(volume,746,20,151,43);
            const int widths[]={127,135,138,88,102,79,79,131};
            const char* actions[]={"Variation","Breakdown","Double kick","Fill","Copy 1 > 2","Clear","Undo","Reset beat"};
            int x=24;
            for(int i=0;i<8;++i){button(Variation+i,actions[i],x,98,widths[i],34);x+=widths[i]+9;}
            button(Ghost,"Ghost",158,517,99,35);
            button(Normal,"Normal",264,517,102,35);
            button(Accent,"Accent",373,517,103,35);
            button(Erase,"Erase",483,517,86,35);
            button(SongPage,"Song / MIDI",571,581,146,34);
            button(Live,"Live kit",731,581,112,34);
            button(Flat,"Original",852,581,114,34);
            const char* labels[]={"Kick","Snare","Toms","Cymbals","Punch","Room","Humanize"};
            for(int i=0;i<DrumMix::size;++i){
                auto& slider=controls[i];slider.setup(c,labels[i],i);
                slider.onValueChange=[this,i]{
                    auto updated=p.drums.mixer();updated.value[i]=int(controls[i].getValue());saveMix(updated);
                };
                place(slider,24+i*136,627,126,91);
            }
            setTheme();readMix();refresh();
        }
        std::function<void()> showSong;
        void start(){
            constexpr const char* mixRu[]={"Бочка","Малый","Томы","Тарелки","Атака","Комната","Живость"};
            for(int i=0;i<DrumMix::size;++i)
                controls[i].setTitle(uiText(controls[i].getComponentID().toRawUTF8(),mixRu[i]));
            volume.setTitle(uiText("Level","Уров."));
            selector.setTitle(uiText("Pattern","Ритм"));
            constexpr const char* ru[]={"Копия 1 > 2","Очистить","Назад","Сброс","Тихо","Обычно","Акцент","Стереть","Живые","Исходные","Песня / MIDI"};
            for(int i=Copy;i<numButtons;i++)buttons[i].setButtonText(uiText(buttons[i].getTitle().toRawUTF8(),ru[i-Copy]));
            updateTools();refresh();startTimerHz(30);if(isShowing())grabKeyboardFocus();}
        void stop(){stopTimer();}
    };
    Surface surface;
    DrumSongView songView;
public:
    explicit DrumView(Processor& proc):surface(proc),songView(proc){
        surface.showSong=[this]{openSong();};songView.showGrid=[this]{open();};
        addChildComponent(songView);
        setComponentID("drumEditor");setOpaque(true);addAndMakeVisible(surface);
    }
    void setStandalone(bool local){songView.setStandalone(local);}
    void open(){songView.stop();songView.setVisible(false);surface.setVisible(true);setVisible(true);toFront(false);surface.start();}
    void openSong(){surface.stop();surface.setVisible(false);songView.setVisible(true);setVisible(true);toFront(false);songView.start();}
    void visibilityChanged()override{if(!isVisible()){surface.stop();songView.stop();}}
    void paint(Graphics& g)override{g.fillAll(Colour(0xff141415));}
    void resized()override{
        const float k=jmax(.01f,jmin(getWidth()/990.f,getHeight()/768.f));
        surface.setTransform(AffineTransform::scale(k).translated((getWidth()-990*k)/2,(getHeight()-768*k)/2));
        songView.setTransform(surface.getTransform());
    }
};
}
