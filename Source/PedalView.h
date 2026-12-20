#pragma once
#include "PedalGuide.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

extern "C" const unsigned char riftStompsBegin[],riftStompsEnd[];

namespace rift {
class PedalView final : public juce::Component, private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Point=juce::Point<float>;
    using G=juce::Graphics;
    using C=juce::Colour;
    using S=juce::String;
    using J=juce::Justification;
    enum Action { Pre,Post,Earlier,Later,Swap,Copy,Remove,Power,Close,
                  Board,Catalog,Starter,Add,Replace,Guide,total };
    enum class Mode { board,catalog,focus };
    using Entry=pedalGuide::Entry;
    static constexpr int modelCount=pedalGuide::count;
    static C colour(unsigned rgb){return C(0xff000000u|rgb);}
    inline static const C accent=colour(0xffab59),ink=colour(0xf5f2eb),muted=colour(0xbdb9b3),
        edge=colour(0x444342),black=colour(0x111112);
    static void text(G& g,Box b,S s,float size,C c,int align=J::centred,
                     bool bold=true,float spacing=0){
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain))
                           .withExtraKerningFactor(spacing));
        g.drawFittedText(s,b.toNearestInt(),J(align),1,.8f);
    }
    static void fill(G& g,Box b,C c,float r=6){
        g.setColour(c);g.fillRoundedRectangle(b,r);
    }
    static void outline(G& g,Box b,C c,float r=6,float w=1){
        g.setColour(c);g.drawRoundedRectangle(b,r,w);
    }
    static void circle(G& g,float x,float y,float radius,C c){
        g.setColour(c);g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
    }
    static void bevel(G& g,float x,float y,float r,C a,C b){
        g.setGradientFill(juce::ColourGradient(a,x-r*.35f,y-r,b,x+r*.35f,y+r,false));
        g.fillEllipse(x-r,y-r,2*r,2*r);
    }
    static void lamp(G& g,float x,float y,C c,bool on,float r){
        circle(g,x,y,r+2,black);
        if(on){
            g.setGradientFill(juce::ColourGradient(c.withAlpha(.64f),x,y,c.withAlpha(0.f),x+r*4,y,true));
            g.fillEllipse(x-4*r,y-4*r,r*8,r*8);
        }
        circle(g,x,y,r,on?c:colour(0x35383c));
        if(on)circle(g,x-.24f*r,y-.32f*r,r*.43f,ink);
    }
    static void mini(G& g,Box b,C c){
        auto x=b.getX()+11,y=b.getCentreY()-14;
        fill(g,{x,y+1,21,29},black,3);fill(g,{x,y,21,28},c.darker(.15f),3);
        fill(g,{x+1,y+1,19,13},c,2);
        for(int i=0;i<2;++i){
            circle(g,x+6+9*i,y+7,3.8f,black);
            g.setColour(ink);g.drawLine(x+6+9*i,y+7,x+5+11*i,y+4,1);
        }
        circle(g,x+10.5f,y+20,4,black);circle(g,x+10.5f,y+20,2.7f,ink);
    }
    static S format(const Pedal::Dial& d,float v){
        S result(v,d.step>=1?0:d.step<.1f?2:1);
        if(uiRussian())result=result.replaceCharacter('.',',');
        S unit=d.unit;
        if(uiRussian()){
            if(unit=="ms")unit=uiText("ms","мс");
            if(unit=="dB")unit=uiText("dB","дБ");
            if(unit=="Hz")unit=uiText("Hz","Гц");
            if(unit=="st")unit=uiText("st","пт");
            if(unit=="s")unit=uiText("s","с");
        }
        return result+((unit.isEmpty()||unit=="%"||unit==":1")?"":" ")+unit;
    }
    static void paragraph(G& g,Box b,S s,float size,C c,int rows){
        g.setColour(c);g.setFont(juce::FontOptions(size));
        g.drawFittedText(s,b.toNearestInt(),J::centredLeft,rows,.9f);
    }
    static void icon(G& g,const Entry& entry,Box b){
        if(!entry.chain()){mini(g,b,colour(pedalGuide::model(entry).colour));return;}
        auto image=juce::ImageCache::getFromMemory(riftStompsBegin,int(riftStompsEnd-riftStompsBegin));
        const int frame=entry.block<6?entry.block:entry.block-3;
        const int x[]={192,544,895},y[]={239,706,1177};
        g.setImageResamplingQuality(G::highResamplingQuality);
        g.drawImage(image,int(b.getX()+7),int(b.getCentreY()-20),28,41,x[frame%3]-155,y[frame/3]-227,310,454);
    }
    class Button final:public juce::TextButton {
    public:
        int item=-1;
        C tint=accent;
        bool active=false,compact=false;
        void paintButton(G& g,bool over,bool pressed)override{
            const float scale=getHeight()/(item>=0?55.f:43.f);
            if(scale<=0)return;
            g.addTransform(juce::AffineTransform::scale(scale));
            auto b=(getLocalBounds().toFloat()/scale).reduced(1);
            auto bg=active?tint:over?colour(0x373534):colour(0x262524);
            fill(g,b,pressed?bg.brighter(.22f):bg);
            outline(g,b,hasKeyboardFocus(false)?ink:active||over?tint:edge);
            if(item>=0){
                auto& entry=pedalGuide::entries[item];
                icon(g,entry,b);
                auto area=b.withTrimmedLeft(42).withTrimmedRight(6);
                PedalView::text(g,area.removeFromTop(31).translated(0,2),getButtonText(),18,ink,J::centredLeft);
                PedalView::text(g,area.translated(0,-3),entry.chain()?uiText("PATH","ЦЕПЬ"):uiText("BOARD","ПЕДАЛБОРД"),
                                14,muted,J::centredLeft,true,.05f);
            }else{
                PedalView::text(g,b.reduced(compact?4.f:8.f,0),getButtonText(),compact?16.f:17.f,
                                !isEnabled()?colour(0x878583):active?black:ink);
            }
        }
    };
    class Control final:public juce::Slider {
    public:
        bool horizontal=false;
        C tint=accent;
        Control(){
            setTextBoxStyle(NoTextBox,false,0,0);
            setMouseDragSensitivity(190);
            setWantsKeyboardFocus(true);
        }
        void paint(G& g)override{
            auto b=getLocalBounds().toFloat().reduced(2);
            if(horizontal){
                auto line=b.reduced(5,0).withSizeKeepingCentre(b.getWidth()-10,4);
                const auto f=float(valueToProportionOfLength(getValue()));
                fill(g,line,colour(0x494848),2);
                fill(g,line.withWidth(line.getWidth()*f),tint,2);
                circle(g,line.getX()+line.getWidth()*f,line.getCentreY(),5.8f,ink);
            }
            if(hasKeyboardFocus(false))outline(g,b,ink);
        }
    };
    PedalRack& rack;
    PedalBoard state;
    Control knobs[4],sliders[4];
    Button buttons[total],tiles[modelCount],variants[pedalGuide::maxVariants];
    Mode mode=Mode::board;
    int selected=-1,revision=-1,hover=-1,drag=-1,drop=-1,guide=0;
    bool post=false,editing=false,ru=false,info=false;
    float scale=1,ox=0,oy=0;
    std::array<float,4> values{};
    bool on=false;
    const Entry& entry()const{return pedalGuide::entries[guide];}
    const Pedal::Model& model()const{return pedalGuide::model(entry());}
    int controls()const{return entry().chain()?pedalGuide::pathModel(entry().block).controls:4;}
    bool valid()const{return selected>=0&&selected<state.count;}
    bool board()const{return mode==Mode::board;}
    bool preview()const{return mode==Mode::focus&&!entry().chain()&&!editing;}
    bool full()const{return state.count==PedalBoard::capacity;}
    static Box row(int i){return {22,165.f+i*40,253,37};}
    int indexFor(int i)const{return i==state.split?-1:i-(i>state.split);}
    int rowAt(Point p)const{
        if(board())for(int i=0;i<=state.count;++i)if(row(i).contains(p))return i;
        return -1;
    }
    Point local(const juce::MouseEvent& e)const{return (e.position-Point{ox,oy})/scale;}
    juce::Rectangle<int> scaled(Box b)const{return (b*scale).translated(ox,oy).toNearestInt();}
    void hideControls(){
        for(auto& c:buttons)c.setVisible(false);
        for(auto& t:tiles)t.setVisible(false);
        for(auto& v:variants)v.setVisible(false);
        for(auto& k:knobs)k.setVisible(false);
        for(auto& s:sliders)s.setVisible(false);
    }
    void place(Button& c,Box b,S label,bool active=false,bool enabled=true,C tint=accent){
        c.active=active&&enabled;c.tint=tint;c.setButtonText(label);c.setEnabled(enabled);
        c.setBounds(scaled(b));c.setVisible(true);
    }
    Box pedalBox()const{return board()?Box{335,204,238,363}:Box{55,203,278,410};}
    Box knobBox(int i)const{
        auto body=pedalBox();
        const int n=controls();
        float w=(body.getWidth()-16)/n;
        return {body.getX()+8+w*i,body.getY()+22,w,90};
    }
    Box fieldBox(int i)const{
        if(board())return {608,224.f+90*i,347,70};
        if(controls()<=2)return {388,269.f+110*i,573,68};
        return {388,279.f+(controls()==3?90:75)*i,573,72};
    }
    Point switchPoint()const{auto b=pedalBox();return {b.getCentreX(),b.getBottom()-68};}
    void sync(){
        if(board()&&!valid())return;
        if(entry().chain()){
            on=effectEnabled&&effectEnabled(entry().block);
            for(int i=0;i<controls();++i)values[i]=readEffect?readEffect(entry().block,i):model().controls[i].init;
        }else if(!preview()&&valid()){
            on=state.slots[selected].enabled;values=state.slots[selected].value;
        }
        for(int i=0;i<controls();++i)for(auto* d:{&knobs[i],&sliders[i]})
            d->setValue(values[i],juce::dontSendNotification);
        auto& b=buttons[Power];
        const bool fixed=entry().chain()&&canBypass&&!canBypass(entry().block);
        if(fixed)on=true;
        b.setEnabled(!fixed&&(!entry().chain()||bool(toggleEffect)));
        b.setTooltip(fixed?uiText("Bypass is available in Advanced","Отключение доступно в расширенном режиме"):S{});
        b.setButtonText(fixed?uiText("Always on","Всегда вкл."):on?uiText("On","Вкл."):uiText("Bypassed","Выкл."));
        b.active=on&&b.isEnabled();
    }
    void layoutCatalog(){
        int index=0,group=-1;
        for(int i=0;i<modelCount;++i){
            auto& e=pedalGuide::entries[i];
            if(group!=e.group){group=e.group;index=0;}
            auto& b=tiles[i];
            const auto& m=pedalGuide::model(e);
            place(b,{22.f+158*index++,136.f+79*group,153,55},m.name,false,true,colour(m.colour));
            b.setTitle(S(m.name)+" "+m.family+(e.chain()?uiText(" path"," в цепи"):uiText(" board"," на педалборде")));
            b.setTooltip(e.description.text());
        }
    }
    void layoutBoard(){
        place(buttons[Pre],{22,97,122,44},"+ PRE",!post&&!full(),!full());
        place(buttons[Post],{151,97,124,44},"+ POST",post&&!full(),!full());
        if(!valid())return;
        place(buttons[Earlier],{315,694,89,44},uiText("Earlier","Раньше"),false,selected>0&&selected!=state.split);
        place(buttons[Later],{409,694,89,44},uiText("Later","Позже"),false,selected+1<state.count&&selected+1!=state.split);
        place(buttons[Swap],{503,694,158,44},selected<state.split?uiText("Move to POST","В POST"):uiText("Move to PRE","В PRE"));
        place(buttons[Copy],{666,694,157,44},uiText("Duplicate","Дублировать"),false,!full());
        place(buttons[Remove],{828,694,138,44},uiText("Remove","Удалить"));
        place(buttons[Guide],{315,608,263,45},uiText("Guide & variants","Описание и варианты"));
        place(buttons[Starter],{608,608,347,45},uiText("Apply starter settings","Применить стартовые настройки"));
    }
    void layoutFocus(){
        int index=0,n=0;
        for(auto& e:pedalGuide::entries)if(e.group==entry().group)++n;
        float spacing=938.f/n;
        for(int i=0;i<modelCount;++i)if(pedalGuide::entries[i].group==entry().group){
            auto& c=variants[index];const auto& m=pedalGuide::model(pedalGuide::entries[i]);
            variantIds[index]=i;
            place(c,{26+index*spacing,88,spacing-5,44},m.name,guide==i,true,colour(m.colour));
            c.setTooltip(pedalGuide::entries[i].description.text());++index;
        }
        place(buttons[Guide],{24,688,218,46},info?uiText("Edit controls","К настройкам"):uiText("About this pedal","О педали"),info);
        place(buttons[Starter],{254,688,243,46},uiText("Starter settings","Стартовые настройки"),
              false,!entry().chain()||bool(applyEffect));
        if(preview()){
            if(valid())place(buttons[Replace],{509,688,162,46},uiText("Replace ","Заменить ")+S(state.slots[selected].model().name));
            place(buttons[Pre],{680,688,90,46},"PRE",!post);
            place(buttons[Post],{773,688,90,46},"POST",post);
            place(buttons[Add],{866,688,103,46},full()?uiText("Full","Занято"):uiText("Add","Добавить"),true,!full());
        }
    }
    void arrange(){
        hideControls();
        place(buttons[Board],{409,14,192,46},uiText("Board  ", "Педалборд  ")+S(state.count)+" / 12",board());
        place(buttons[Catalog],{609,14,183,46},uiText("Catalog","Каталог"),mode==Mode::catalog);
        place(buttons[Close],{824,14,144,46},fromChain&&fromChain()?uiText("< Chain","К цепочке"):uiText("Done","Готово"));
        if(mode==Mode::catalog){layoutCatalog();return;}
        if(board()){layoutBoard();if(!valid())return;}
        else layoutFocus();
        const auto tint=colour(model().colour);
        if(!preview())place(buttons[Power],board()?Box{830,104,126,44}:Box{803,688,165,46},
                           {},false,!entry().chain()||bool(toggleEffect),tint);
        for(int i=0;i<controls();++i){
            auto d=model().controls[i];
            auto& k=knobs[i];auto& r=sliders[i];
            for(auto* c:{&k,&r}){
                c->setName(pedalGuide::controlLabel(d.label));c->setTooltip(entry().notes[i].text());
                c->setEnabled(!entry().chain()||bool(writeEffect));c->tint=tint;
                c->setRange(d.lo,d.hi,d.step);c->setDoubleClickReturnValue(true,d.init);
            }
            k.setBounds(scaled(knobBox(i)));k.setVisible(!info);
            auto f=fieldBox(i);r.setBounds(scaled(f.removeFromBottom(34)));r.setVisible(!info);
        }
        sync();
    }
    void update(){
        if(!valid())selected=-1;
        if(board()&&valid())guide=pedalGuide::byType(state.slots[selected].type);
        drag=drop=-1;ru=uiRussian();arrange();repaint();
    }
    void pull(){
        // Loading a new tone must not leave a replace button targeting a
        // different pedal at the same slot number in the new board.
        if(revision!=rack.revision()&&mode==Mode::focus&&!entry().chain()){
            if(editing)mode=Mode::board;
            editing=info=false;selected=-1;
        }
        revision=rack.revision();state=rack.board();
        if(editing&&(!valid()||state.slots[selected].type!=entry().type))editing=false;
        if(board()&&!valid())selected=firstInSection();
        update();
    }
    void publish(bool refresh=true){
        if(!rack.set(state)){pull();return;}
        revision=rack.revision();
        if(refresh)update();else repaint();
        if(changed)changed();
    }
    void focus(int i,bool slot=false){
        if(!juce::isPositiveAndBelow(i,modelCount))return;
        mode=Mode::focus;guide=i;editing=slot;info=false;
        if(preview())values=Pedal::make(Pedal::Type(entry().type)).value;
        update();
    }
    int firstInSection()const{
        return post?(state.count>state.split?state.split:-1):(state.split?0:-1);
    }
    void choose(int index){
        mode=Mode::board;editing=info=false;selected=index;
        if(valid())post=index>=state.split;
        update();
    }
    void adjust(int i,float v){
        if(mode==Mode::catalog||i>=controls()||(board()&&!valid()))return;
        if(!entry().chain()&&!preview()&&revision!=rack.revision()){pull();return;}
        values[i]=v;
        knobs[i].setValue(v,juce::dontSendNotification);
        sliders[i].setValue(v,juce::dontSendNotification);
        if(entry().chain()){
            if(writeEffect)writeEffect(entry().block,i,v);
        }else if(!preview()){
            state.slots[selected].adjust(i,v);publish(false);
        }
        repaint();
    }
    void action(int a){
        if(a==Close){setVisible(false);return;}
        if(revision!=rack.revision()){pull();return;}
        if(a==Board){choose(valid()?selected:firstInSection());return;}
        if(a==Catalog){mode=Mode::catalog;editing=info=false;update();return;}
        if(a==Pre||a==Post){
            post=a==Post;
            if(board()){selected=-1;action(Catalog);}
            else update();
            return;
        }
        if(mode==Mode::catalog||(board()&&!valid()))return;
        if(a==Guide){if(board())focus(guide,true);else{info=!info;update();}return;}
        if(a==Starter){
            info=false;values=pedalGuide::starter(entry());
            if(entry().chain()){
                if(applyEffect)applyEffect(entry().block,values);
            }else if(!preview()){
                state.slots[selected].value=values;publish();return;
            }
            update();return;
        }
        if(a==Add||a==Replace){
            if(!preview())return;
            auto p=Pedal::make(Pedal::Type(entry().type));
            for(int i=0;i<4;i++)p.adjust(i,values[i]);
            if(a==Add){
                const int dest=post?state.count:state.split;
                if(!state.insert(p,dest,post))return;
                selected=dest;
            }else{
                if(!valid())return;
                p.id=state.slots[selected].id;p.enabled=state.slots[selected].enabled;state.slots[selected]=p;
            }
            mode=Mode::board;editing=info=false;post=selected>=state.split;publish();return;
        }
        if(entry().chain()){
            if(a==Power&&toggleEffect&&(!canBypass||canBypass(entry().block))){toggleEffect(entry().block);sync();repaint();}
            return;
        }
        if(!valid()||preview())return;
        if(a!=Power&&!board())return;
        const bool after=selected>=state.split;
        if(a==Earlier||a==Later||a==Swap){
            const int to=a==Swap?(after?state.split:state.count-1):selected+(a==Earlier?-1:1);
            if(!state.move(selected,to,a==Swap?!after:after))return;
            selected=to;
        }else if(a==Copy){
            if(!state.insert(state.slots[selected],selected+1,after))return;
            ++selected;
        }else if(a==Remove){
            state.erase(selected);selected=std::min(selected,state.count-1);
        }else if(a==Power)state.slots[selected].enabled=!state.slots[selected].enabled;
        else return;
        post=valid()&&selected>=state.split;publish();
    }
    void drawBoard(G& g){
        text(g,{23,693,252,44},full()?uiText("Full · 12 pedals","Все 12 мест заняты"):
             uiText("Drag to move · LED to bypass","Перетаскивай · LED вкл./выкл."),16,muted);
        g.setColour(edge);g.drawVerticalLine(294,93,742);
        for(int i=0;i<=state.count;++i){
            auto b=row(i);
            if(i==state.split){
                fill(g,b,accent.withAlpha(.12f));outline(g,b,accent.withAlpha(.4f));
                text(g,b,uiText("RIFT   /   SIGNAL PATHS","RIFT   /   ЦЕПОЧКИ"),16,accent,J::centred,true,.06f);
            }else{
                const int index=indexFor(i);
                const auto& p=state.slots[index];const auto c=colour(p.model().colour);
                fill(g,b,index==selected?c.withAlpha(.18f):hover==i?colour(0x363534):colour(0x262524));
                if(index==selected)outline(g,b,c,6,1.5f);
                for(int j=0;j<3;j++)for(int k=0;k<2;k++)
                    circle(g,b.getX()+13+5*k,b.getY()+13+5*j,1.3f,muted);
                text(g,{49,b.getY(),47,37},index<state.split?"PRE":"POST",14,muted);
                fill(g,{101,b.getY()+8,4,21},c,2);
                text(g,{117,b.getY(),115,37},p.model().name,19,p.enabled?ink:muted,J::centredLeft);
                lamp(g,252,b.getCentreY(),c,p.enabled,6);
            }
            if(drop==i)outline(g,b.expanded(1),accent,6,2);
        }
        if(!valid()){
            for(int i=0;i<5;i++){
                auto b=Box{488.f+61*i,248,44,55};
                mini(g,b,colour(Pedal::models[i].colour));
            }
            auto title=state.count?S(post?"POST":"PRE")+uiText(" is empty"," пуст"):
                                  uiText("Choose where to add a pedal","Выбери место для педали");
            text(g,{322,312,625,52},title,30,ink);
            text(g,{322,384,625,34},uiText("+ PRE before both paths","+ PRE перед обеими цепочками"),20,accent);
            text(g,{322,420,625,34},uiText("+ POST after the mix","+ POST после смешивания"),20,accent);
            text(g,{322,496,625,38},uiText("Browse models without changing the sound.","Просмотр каталога не меняет звучание."),18,muted);
            return;
        }
        text(g,{317,100,499,47},S(model().name)+"   /   "+S(selected<state.split?"PRE":"POST"),26,ink,J::centredLeft);
        paragraph(g,{608,151,350,68},entry().description.text(),17,muted,3);
    }
    void drawHardware(G& g){
        const auto b=pedalBox();auto c=colour(model().colour);
        C metal=colour(0x141418);
        // Keep the entire front panel live, including the rotary controls.
        if(!board()){
            auto area=Box{0,147,365,477};
            g.setGradientFill(juce::ColourGradient(colour(0x333233),145,347,colour(0x151515),379,416,true));
            g.fillRect(area);
            for(int x=5;x<364;x+=8)for(int y=155;y<618;y+=8)
                if(!b.contains(float(x),float(y)))circle(g,float(x),float(y),.84f,colour(0x090909));
            g.setGradientFill(juce::ColourGradient(black,0,391,colour(0x070707),0,412,false));
            g.fillRect(0,395,365,24);
            g.setColour(colour(0x343233));g.drawLine(0,398,365,398,2);
        }
        for(int i=0;i<10;i++)fill(g,b.translated(2,13).expanded(float(i)),black.withAlpha(.09f),17);
        float centre=b.getCentreY();
        for(float x:{b.getX()-16,b.getRight()-2}){
            juce::ColourGradient jack(metal,x,centre-18,metal,x,centre+20,false);
            jack.addColour(.22,colour(0xafafae));jack.addColour(.43,colour(0x6a6b69));
            jack.addColour(.65,colour(0x383735));jack.addColour(.95,colour(0x92928d));
            g.setGradientFill(jack);g.fillRoundedRectangle(x,centre-18,18,40,2);
        }
        fill(g,b.translated(0,8),c.darker(1.45f),16);
        juce::ColourGradient enclosure(c.brighter(.27f),b.getX(),b.getY(),c.darker(.27f),b.getRight(),b.getBottom(),false);
        enclosure.addColour(.37,c);enclosure.addColour(.78,c.darker(.07f));
        g.setGradientFill(enclosure);g.fillRoundedRectangle(b,16);
        outline(g,b.reduced(2),ink.withAlpha(.49f),14,2);
        outline(g,b.reduced(5),black.withAlpha(.21f),11,1);
        const auto shown=info?pedalGuide::starter(entry()):values;
        for(int i=0;i<controls();++i){
            auto pos=knobBox(i);
            auto& d=model().controls[i];
            float x=pos.getCentreX(),y=pos.getY()+36;
            float radius=std::min(pos.getWidth()*.36f,30.f);
            float amount=juce::jlimit(0.f,1.f,(shown[i]-d.lo)/(d.hi-d.lo));
            for(int j=0;j<=12;j++){
                float a=(j/12.f-.5f)*4.85f;
                circle(g,x+(radius+5)*std::sin(a),y-(radius+5)*std::cos(a),1.25f,black.withAlpha(j/12.f<=amount?1.f:.55f));
            }
            circle(g,x,y+3,radius+2,black.withAlpha(.34f));circle(g,x,y,radius+1,metal);
            bevel(g,x,y,radius,colour(0x747579),metal);
            bevel(g,x,y,radius*.92f,colour(0x3e3d3b),colour(0x0d0e0e));
            float a=(amount-.5f)*4.85f,dx=std::sin(a),dy=-std::cos(a);
            g.setColour(ink);g.drawLine(x+dx*radius*.27f,y+dy*radius*.27f,x+dx*radius*.87f,y+dy*radius*.87f,3.2f);
            S label=d.label;
            if(label=="Threshold")label="Thresh";
            if(label=="Feedback")label="F.back";
            if(label=="Reduction")label="Reduce";
            if(label=="Pre-delay")label="Pre";
            if(label=="High cut")label="Hi cut";
            text(g,{pos.getX(),y+34,pos.getWidth(),20},label.toUpperCase(),14,metal);
        }
        auto branded=b.withSizeKeepingCentre(b.getWidth()-35,81);
        g.setColour(metal.withAlpha(.7f));
        g.drawLine(branded.getX(),branded.getY(),branded.getRight(),branded.getY(),2.6f);
        g.drawLine(branded.getX(),branded.getBottom(),branded.getRight(),branded.getBottom(),2.6f);
        text(g,branded.removeFromTop(50).translated(0,3),model().name,39,metal,J::centred,true,-.04f);
        text(g,branded.translated(0,-2),S(model().family).toUpperCase(),15,metal,J::centred,true,.13f);
        auto p=switchPoint();
        lamp(g,p.x,p.y-52,colour(0xffcc48),on&&!preview(),8);
        circle(g,p.x,p.y+5,37,black.withAlpha(.27f));
        bevel(g,p.x,p.y,36,ink,colour(0x616969));
        bevel(g,p.x,p.y,34,colour(0x414849),ink);
        bevel(g,p.x,p.y,28,ink,black);
        bevel(g,p.x,p.y,24,ink,colour(0x878d8d));
        bevel(g,p.x,p.y,21,colour(0xbabcbb),ink);
    }
    void drawFocus(G& g){
        auto tint=colour(model().colour);
        const auto& e=entry();
        text(g,{388,148,348,49},S(model().name),32,ink,J::centredLeft);
        text(g,{718,150,240,44},e.chain()?uiText("SIGNAL PATH","В ЦЕПОЧКЕ"):
             preview()?uiText("PREVIEW · BOARD","ПРОСМОТР"):S(selected<state.split?"PRE":"POST")+"   /   "+S(selected+1),
             16,tint,J::centredRight,true,.04f);
        paragraph(g,{388,194,570,70},e.description.text(),19,muted,3);
        if(info){
            fill(g,{380,267,586,117},tint.withAlpha(.094f));
            text(g,{396,273,550,30},uiText("How to try it · suggested values below","Как попробовать · стартовые значения ниже"),19,tint,J::centredLeft);
            paragraph(g,{396,300,555,78},e.tip.text(),17,ink,4);
        }else{
            if(controls()<=2){
                float y=controls()==1?424.f:503.f;
                fill(g,{380,y,586,117},tint.withAlpha(.08f));
                text(g,{396,y+5,554,32},uiText("How to try it","Как попробовать"),19,tint,J::centredLeft);
                paragraph(g,{396,y+34,556,78},e.tip.text(),18,ink,4);
            }else{
                paragraph(g,{388,controls()==3?556.f:592.f,575,68},e.tip.text(),17,muted,3);
            }
        }
        if(entry().chain()&&canBypass&&!canBypass(entry().block))
            text(g,{505,688,291,46},uiText("Bypass in Advanced mode","Обход в расширенном режиме"),16,muted);
        if(preview())paragraph(g,{35,633,322,37},full()?uiText("12 of 12 slots in use","Все 12 мест заняты"):
                   uiText("Add a pedal to hear it.","Добавь педаль, чтобы услышать её."),16,muted,2);
    }
    void drawParameters(G& g){
        auto initial=pedalGuide::starter(entry());
        for(int i=0;i<controls();++i){
            auto& d=model().controls[i];auto tint=colour(model().colour);
            const auto title=pedalGuide::controlLabel(d.label);
            if(info){
                float y=392.f+i*68;
                text(g,{389,y,420,25},title,17,ink,J::centredLeft);
                text(g,{814,y,145,25},format(d,initial[i]),17,tint,J::centredRight);
                paragraph(g,{389,y+23,570,42},entry().notes[i].text(),16,muted,2);
            }else{
                auto label=fieldBox(i).removeFromTop(35);
                text(g,label,title,19,ink,J::centredLeft);
                text(g,label,format(d,values[i]),19,tint,J::centredRight);
                if(!board()&&controls()<=2)
                    paragraph(g,{388,fieldBox(i).getBottom(),573,38},entry().notes[i].text(),16,muted,2);
            }
        }
    }
    void timerCallback()override{
        if(revision!=rack.revision())pull();
        else if(ru!=uiRussian())update();
        else if(mode==Mode::focus&&entry().chain()){
            auto old=values;bool was=on;sync();if(old!=values||was!=on)repaint();
        }
    }
public:
    std::function<bool()> fromChain;
    std::function<void()> changed;
    std::function<void(int,const std::array<float,4>&)> applyEffect;
    std::function<float(int,int)> readEffect;
    std::function<void(int,int,float)> writeEffect;
    std::function<bool(int)> effectEnabled;
    std::function<void(int)> toggleEffect;
    std::function<bool(int)> canBypass;
    explicit PedalView(PedalRack& owner):rack(owner){
        setComponentID("pedals");setWantsKeyboardFocus(true);
        const char* labels[]={"PRE","POST","Earlier","Later","Move to POST","Duplicate","Remove","On","Close",
                              "Board","Catalog","Starter","Add","Replace","Guide"};
        static_assert(std::size(labels)==total);
        for(int i=0;i<total;++i){
            auto& b=buttons[i];addChildComponent(b);b.setComponentID(labels[i]);
            b.onClick=[this,i]{action(i);};
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        for(int i=0;i<modelCount;++i){
            auto& t=tiles[i];addChildComponent(t);t.item=i;
            const auto& e=pedalGuide::entries[i];
            t.setComponentID(e.chain()?"path"+S(e.block):"model"+S(e.type));
            t.onClick=[this,i]{focus(i);};t.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        for(int i=0;i<pedalGuide::maxVariants;++i){
            auto& t=variants[i];addChildComponent(t);t.compact=true;
            t.setComponentID("variant"+S(i));t.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            t.onClick=[this,i]{
                int id=variantIds[i];
                if(guide==id)return;
                focus(id,valid()&&pedalGuide::entries[id].type==state.slots[selected].type);
            };
        }
        for(int i=0;i<4;i++)for(auto* d:{&knobs[i],&sliders[i]}){
            addChildComponent(*d);d->horizontal=d==&sliders[i];
            d->setSliderStyle(d->horizontal?juce::Slider::LinearHorizontal:juce::Slider::RotaryVerticalDrag);
            d->setMouseCursor(d->horizontal?juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::UpDownResizeCursor);
            d->setComponentID((d->horizontal?"range":"dial")+S(i));
            d->onValueChange=[this,i,d]{adjust(i,float(d->getValue()));};
        }
        pull();
    }
    void open(){openSection(false);}
    void openSection(bool after){
        mode=Mode::board;post=after;editing=info=false;
        revision=rack.revision();state=rack.board();
        selected=firstInSection();
        update();present();
    }
    void openCatalog(bool after){
        mode=Mode::catalog;post=after;editing=info=false;selected=-1;
        pull();present();
    }
    void openEffect(int block){
        int i=block==12?pedalGuide::byType(Pedal::Compressor):pedalGuide::byBlock(block);
        if(i<0){openCatalog(false);return;}
        selected=-1;post=block>=9&&block<=11;
        mode=Mode::catalog;pull();focus(i);present();
    }
    void visibilityChanged()override{
        if(isVisible())startTimerHz(12);else stopTimer();
    }
    void resized()override{
        scale=std::min(getWidth()/990.f,getHeight()/768.f);
        ox=(getWidth()-scale*990)*.5f;oy=(getHeight()-scale*768)*.5f;
        arrange();
    }
    void paint(G& g)override{
        g.fillAll(colour(0x151515));
        g.addTransform(juce::AffineTransform::scale(scale).translated(ox,oy));
        fill(g,{0,0,990,73},colour(0x201f1e),0);
        g.setColour(edge);g.drawHorizontalLine(72,0,990);
        g.setColour(accent);
        for(int i=0;i<3;i++)g.drawLine(23+i*9.f,47,35+i*9.f,26,5);
        auto heading=mode==Mode::catalog?uiText("Pedals · 38 models","Педали · 38 моделей"):
                     board()?uiText("Pedalboard","Педалборд"):pedalGuide::families[entry().group].text();
        text(g,{66,13,328,47},heading,27,ink,J::centredLeft);
        if(mode==Mode::catalog){
            text(g,{25,77,950,34},uiText("Choose a model. Path edits a built-in effect. Board lets you add pedals before or after the paths.",
                "Выбери эффект для цепочки или добавь педаль до или после обеих цепочек."),17,muted,J::centredLeft,false);
            for(int i=0;i<pedalGuide::groups;++i)text(g,{25,109.f+i*79,940,27},pedalGuide::families[i].text(),19,ink,J::centredLeft);
            return;
        }
        if(board()){drawBoard(g);if(!valid())return;}
        else drawFocus(g);
        drawHardware(g);drawParameters(g);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        auto p=local(e);int over=rowAt(p);
        if(over!=hover){hover=over;repaint();}
        setMouseCursor(over>=0||(!preview()&&mode!=Mode::catalog&&p.getDistanceFrom(switchPoint())<40)?
                       juce::MouseCursor::PointingHandCursor:juce::MouseCursor::NormalCursor);
    }
    void mouseExit(const juce::MouseEvent&)override{hover=-1;repaint();}
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        drag=drop=-1;auto p=local(e);
        if(mode==Mode::catalog||(board()&&!valid()&&rowAt(p)<0))return;
        if(!preview()&&p.getDistanceFrom(switchPoint())<40){action(Power);return;}
        int r=rowAt(p);if(r<0||r==state.split)return;
        choose(indexFor(r));
        if(p.x>230)action(Power);else drag=selected;
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(drag<0||e.getDistanceFromDragStart()<4)return;
        drop=rowAt(local(e));repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        if(drag>=0&&drop>=0&&rowAt(local(e))==drop&&revision==rack.revision()){
            const bool after=drop==state.split?drag<state.split:drop>state.split;
            const int dest=drop-(after?1:0);
            if(state.move(drag,dest,after)){selected=dest;post=after;publish();}
        }
        drag=drop=-1;repaint();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k==juce::KeyPress::escapeKey){
            if(drag>=0){drag=drop=-1;repaint();}
            else if(info){info=false;update();}
            else action(Close);
        }else if(k==juce::KeyPress::spaceKey)action(Power);
        else if(!board()||!valid())return false;
        else if(k==juce::KeyPress::deleteKey||k==juce::KeyPress::backspaceKey)action(Remove);
        else if(k==juce::KeyPress::upKey)action(Earlier);
        else if(k==juce::KeyPress::downKey)action(Later);
        else return false;
        return true;
    }
private:
    int variantIds[pedalGuide::maxVariants]{};
    void present(){
        setVisible(true);toFront(true);
        if(isShowing())grabKeyboardFocus();
    }
};
}
