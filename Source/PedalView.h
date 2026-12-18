#pragma once
#include "PedalRack.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace rift {
class PedalView final : public juce::Component, private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Point=juce::Point<float>;
    using G=juce::Graphics;
    using C=juce::Colour;
    using S=juce::String;
    using Path=juce::Path;
    using J=juce::Justification;
    enum Action { Pre,Post,Earlier,Later,Swap,Copy,Remove,Power,Close,total };
    static C colour(unsigned rgb){return C(0xff000000u|rgb);}
    inline static const C accent=colour(0xff995d),ink=colour(0xf5f2eb),muted=colour(0x9ca6af),
        edge=colour(0x32383d),black=colour(0x101215);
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
    static Box library(int i){return {22,124.f+i*44,220,41};}
    static Box row(int i){return {269,124.f+i*44,264,41};}
    static Box dial(int i){return {602.f+159*(i%2),148.f+136*(i/2),134,131};}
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
    static void drawKnob(G& g,Box b,const Pedal::Dial& d,float v,bool focus){
        float x=b.getCentreX(),y=b.getY()+60;
        const float amount=(v-d.lo)/(d.hi-d.lo);
        for(int k=0;k<=24;++k){
            const float a=(k/24.f-.5f)*4.65f;
            float dx=std::sin(a),dy=-std::cos(a),len=k%6==0?49:46;
            g.setColour(black.withAlpha(k/24.f<=amount?1.f:.46f));
            g.drawLine(x+42*dx,y+42*dy,x+len*dx,y+len*dy,k%6==0?2.6f:1.55f);
        }
        for(int i=0;i<6;i++)circle(g,x+1,y+5,35+i,black.withAlpha(.095f));
        circle(g,x,y,37,black);
        bevel(g,x,y,35,colour(0x53575a),black);
        for(int i=0;i<48;i++){
            const float a=i*pi/24,dx=std::sin(a),dy=std::cos(a);
            g.setColour(black.withAlpha(.73f));
            g.drawLine(x+30*dx,y+30*dy,x+35*dx,y+35*dy,2);
        }
        bevel(g,x,y-1,30,colour(0x686b6b),colour(0x07080b));
        bevel(g,x,y-1,28,colour(0x35383a),colour(0x101012));
        float a=(amount-.5f)*4.65f;
        g.setColour(focus?accent:ink);
        g.drawLine(x+std::sin(a)*24,y-std::cos(a)*24,x+std::sin(a)*35,y-std::cos(a)*35,4);
        S value=S(v,d.step<1?1:0)+d.unit;
        text(g,{x-23,y-12,46,24},value,15,ink);
        text(g,{x-68,y+36,136,28},S(d.label).toUpperCase(),16,black,J::centred,true,.07f);
    }
    // A different silkscreen for each circuit family, drawn in enclosure coordinates.
    static void print(G& g,int kind,float x,float y){
        g.setColour(black);
        for(int j=0;j<3;j++){
            Path trace;
            for(int i=0;i<=100;i++){
                float t=i*.01f;
                float w=std::sin(2*pi*t),v=0;
                switch(kind){
                    case Pedal::Moss:v=std::tanh(2.6f*w);break;
                    case Pedal::Amber:v=std::max(-.4f,w);break;
                    case Pedal::Razor:v=t<.5f?2*t:2*t-2;break;
                    case Pedal::Gate:v=t<.28f||t>.72f?-.7f:.7f;break;
                    case Pedal::Compressor:v=std::clamp(2*w,-.72f,.72f);break;
                    case Pedal::Limiter:v=std::min(.6f,std::abs(w));break;
                    case Pedal::Whammy:v=std::sin(4*pi*t*t);break;
                    case Pedal::Harmony:v=std::sin((j+1)*pi*t);break;
                    case Pedal::Octave:v=std::sin((1<<j)*pi*t);break;
                    case Pedal::Shimmer:v=std::sin((2+j)*pi*t)*t;break;
                    case Pedal::Hall:v=std::sin(8*pi*t)*(1-t);break;
                    case Pedal::Plate:v=std::sin(12*pi*t)*std::sin(pi*t);break;
                    default:v=std::sin(6*pi*t)*std::exp(-2*t);break;
                }
                Point p{x+64*t,y+j*6-10*v};
                if(!i)trace.startNewSubPath(p);else trace.lineTo(p);
            }
            g.strokePath(trace,juce::PathStrokeType(2.3f));
        }
    }
    class Control final : public juce::Slider {
    public:
        Control(){
            setSliderStyle(RotaryVerticalDrag);
            setTextBoxStyle(NoTextBox,false,0,0);
            setMouseDragSensitivity(190);
            setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
            setWantsKeyboardFocus(true);
        }
        void paint(G& g)override{
            if(hasKeyboardFocus(false)){
                g.setColour(ink);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3),9,1);
            }
        }
    };
    class Command final : public juce::TextButton {
    public:
        bool highlight=false;
        void paintButton(G& g,bool hover,bool pressed)override{
            const float h=float(getHeight());
            auto b=getLocalBounds().toFloat().reduced(1);
            if(!isEnabled())g.setOpacity(.4f);
            C bg=highlight?accent:hover?colour(0x393e45):colour(0x22262b);
            fill(g,b,pressed?bg.brighter(.22f):bg);
            outline(g,b,hasKeyboardFocus(false)?ink:highlight?accent:edge);
            PedalView::text(g,b,getButtonText(),h*.44f,highlight?black:isEnabled()?ink:colour(0x686c71));
        }
    };
    PedalRack& rack;
    PedalBoard state;
    Control knobs[4];
    Command commands[total];
    int selected=-1,revision=-1,hoverLib=-1,hoverRow=-1,drag=-1,drop=-1;
    bool post=false;
    float scale=1,ox=0,oy=0;
    bool valid()const{return selected>=0&&selected<state.count;}
    Pedal current()const{return valid()?state.slots[selected]:Pedal::make(Pedal::Moss);}
    int indexFor(int rowIndex)const{return rowIndex==state.split?-1:rowIndex-(rowIndex>state.split);}
    int rowAt(Point p)const{
        for(int i=0;i<=state.count;++i)if(row(i).contains(p))return i;
        return -1;
    }
    Point local(const juce::MouseEvent& e)const{return (e.position-Point{ox,oy})/scale;}
    juce::Rectangle<int> scaled(Box b)const{return (b*scale).translated(ox,oy).toNearestInt();}
    void update(){
        if(!valid())selected=state.count?0:-1;
        const auto p=current();
        for(int i=0;i<4;i++){
            auto& k=knobs[i];
            auto d=p.model().controls[i];
            k.setName(d.label);k.setTooltip(S(d.label)+"   /   Drag to adjust, double-click to reset");
            k.setRange(d.lo,d.hi,d.step);k.setDoubleClickReturnValue(true,d.init);
            k.setValue(p.value[i],juce::dontSendNotification);
            k.setEnabled(valid());
        }
        for(int i=Earlier;i<=Power;i++)commands[i].setEnabled(valid());
        commands[Pre].highlight=!post;commands[Post].highlight=post;
        commands[Earlier].setEnabled(valid()&&selected>0&&selected!=state.split);
        commands[Later].setEnabled(valid()&&selected+1<state.count&&selected+1!=state.split);
        commands[Swap].setButtonText(selected<state.split?"Move to POST":"Move to PRE");
        commands[Power].setEnabled(true);commands[Power].highlight=!valid()||p.enabled;
        commands[Power].setButtonText(!valid()?"Add Moss":p.enabled?"On":"Bypassed");
        commands[Copy].setEnabled(valid()&&state.count<PedalBoard::capacity);
        repaint();
    }
    void pull(){
        revision=rack.revision();state=rack.board();
        drag=drop=-1;update();
    }
    void publish(bool refresh=true){
        if(!rack.set(state)){pull();return;}
        revision=rack.revision();
        if(refresh)update();else repaint();
        if(changed)changed();
    }
    void add(Pedal::Type type){
        if(!state.add(type,post))return;
        selected=(post?state.count:state.split)-1;publish();
    }
    void action(int a){
        if(a==Close){setVisible(false);return;}
        if(a==Pre||a==Post){post=a==Post;update();return;}
        if(!valid()){if(a==Power)add(Pedal::Moss);return;}
        const bool after=selected>=state.split;
        if(a==Earlier||a==Later||a==Swap){
            const int to=a==Swap?(after?state.split:state.count-1):selected+(a==Earlier?-1:1);
            if(!state.move(selected,to,a==Swap?!after:after))return;
            selected=to;
        }else if(a==Copy){
            if(!state.insert(current(),selected+1,after))return;
            ++selected;
        }else if(a==Remove){
            state.erase(selected);selected=std::min(selected,state.count-1);
        }else if(a==Power)state.slots[selected].enabled=!current().enabled;
        publish();
    }
    void renderPedal(G& g){
        const auto p=current();
        const auto c=colour(p.model().colour);
        Box b{572,126,356,476};
        for(int i=0;i<12;++i)fill(g,b.translated(2,13).expanded(float(i)),black.withAlpha(.09f),17);
        for(float x:{558.f,924.f}){
            fill(g,{x,231,17,42},colour(0x44484c),3);
            fill(g,{x+3,235,11,34},colour(0xbabbb7),2);
            fill(g,{x+3,244,11,14},ink,1);
        }
        fill(g,b.translated(0,9),c.darker(1.45f),18);
        juce::ColourGradient enclosure(c.brighter(.28f),595,126,c.darker(.22f),881,602,false);
        enclosure.addColour(.37,c);enclosure.addColour(.78,c.darker(.09f));
        g.setGradientFill(enclosure);g.fillRoundedRectangle(b,18);
        outline(g,b.reduced(2),ink.withAlpha(.48f),16,2);
        outline(g,b.reduced(7),black.withAlpha(.36f),11,1.5f);
        for(int i=0;i<4;i++){
            float x=i%2?903:597,y=i<2?150:579;
            circle(g,x,y,7,black.withAlpha(.66f));bevel(g,x,y,5.5f,ink,colour(0x6a6e71));
            g.setColour(black);g.drawLine(x-3,y+3,x+3,y-3,1.3f);
            auto& d=p.model().controls[i];
            drawKnob(g,dial(i),d,p.value[i],knobs[i].hasKeyboardFocus(false));
        }
        print(g,p.type,598,438);print(g,p.type,838,438);
        text(g,{662,411,176,58},S(p.model().name).toUpperCase(),48,black,J::centred,true,-.04f);
        text(g,{583,465,334,22},S(p.model().family).toUpperCase(),16,black,J::centred,true,.17f);
        lamp(g,682,542,colour(0xff532a),valid()&&p.enabled,7);
        text(g,{800,532,83,22},"RIFT",20,black,J::centred,true,.18f);
        circle(g,751,547,39,black.withAlpha(.28f));
        bevel(g,750,542,37,ink,colour(0x616969));
        bevel(g,750,542,34,colour(0x414849),ink);
        bevel(g,750,542,26,black,colour(0x555859));
        bevel(g,750,541,23,ink,colour(0x878d8d));
        bevel(g,750,541,19,colour(0xa6a7a5),ink);
    }
    void timerCallback()override{if(revision!=rack.revision())pull();}
public:
    std::function<void()> changed;
    explicit PedalView(PedalRack& owner):rack(owner){
        setComponentID("pedals");setWantsKeyboardFocus(true);
        const char* labels[]={"PRE","POST","Earlier","Later","Move to POST","Duplicate","Remove","On","Close"};
        for(int i=0;i<total;i++){
            auto& b=commands[i];addAndMakeVisible(b);b.setComponentID(labels[i]);b.setButtonText(labels[i]);
            b.onClick=[this,i]{action(i);};
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        for(int i=0;i<4;++i){
            auto& k=knobs[i];addAndMakeVisible(k);k.setComponentID("dial"+S(i));
            k.onValueChange=[this,i]{
                if(!valid())return;
                state.slots[selected].adjust(i,float(knobs[i].getValue()));publish(false);
            };
        }
        pull();
    }
    void open(){
        pull();setVisible(true);toFront(true);
        if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        if(isVisible())startTimerHz(12);else stopTimer();
    }
    void resized()override{
        scale=std::min(getWidth()/990.f,getHeight()/768.f);
        ox=(getWidth()-scale*990)*.5f;oy=(getHeight()-scale*768)*.5f;
        const Box bounds[]{
            {22,708,106,38},{136,708,106,38},
            {573,635,95,40},{676,635,95,40},{779,635,149,40},
            {573,687,119,40},{700,687,105,40},{813,687,115,40},{867,24,101,39}
        };
        for(int i=0;i<total;++i)commands[i].setBounds(scaled(bounds[i]));
        for(int i=0;i<4;++i)knobs[i].setBounds(scaled(dial(i)));
    }
    void paint(G& g)override{
        g.fillAll(colour(0x131619));
        g.addTransform(juce::AffineTransform::scale(scale).translated(ox,oy));
        fill(g,{0,0,990,83},colour(0x1b1e22),0);
        g.setColour(edge);g.drawHorizontalLine(82,0,990);g.drawVerticalLine(256,100,748);
        g.drawVerticalLine(546,100,748);
        g.setColour(accent);
        for(int i=0;i<3;i++)g.drawLine(26+i*10.f,54,38+i*10.f,30,6);
        text(g,{73,18,330,48},"Pedalboard",36,ink,J::centredLeft);
        text(g,{330,18,511,48},S(state.split)+" PRE     /     RIFT     /     "+S(state.count-state.split)+" POST",
             17,muted,J::centredRight,true,.09f);
        text(g,{24,92,218,24},"ADD A PEDAL",15,muted,J::centredLeft,true,.11f);
        text(g,{270,92,230,24},"SIGNAL PATH",15,muted,J::centredLeft,true,.11f);
        text(g,{448,92,82,24},S(state.count)+" / 12",16,muted,J::centredRight);
        text(g,{570,92,358,24},valid()?S(selected<state.split?"PRE":"POST")+"   /   "+S(selected+1)+"   /   "+S(current().model().family).toUpperCase():"PREVIEW",
            15,muted,J::centred,true,.1f);
        bool full=state.count==PedalBoard::capacity;
        for(int i=0;i<Pedal::types;i++){
            auto b=library(i);auto m=Pedal::models[i];
            fill(g,b,i==hoverLib&&!full?colour(0x343b40):colour(0x202428));
            mini(g,b,colour(m.colour));
            text(g,b.withTrimmedLeft(43).withTrimmedRight(23),m.family,17,ink,J::centredLeft);
            if(!full)text(g,b.removeFromRight(32),"+",25,accent);
        }
        for(int i=0;i<=state.count;i++){
            auto b=row(i);int index=indexFor(i);
            if(i==state.split){
                fill(g,b,accent.withAlpha(.10f));outline(g,b,accent.withAlpha(.38f));
                text(g,b,"RIFT   /   MAIN RIG",15,accent,J::centred,true,.11f);
            }else{
                auto p=state.slots[index];auto c=colour(p.model().colour);
                fill(g,b,index==selected?c.withAlpha(.17f):hoverRow==i?colour(0x343b40):colour(0x22262a));
                if(index==selected)outline(g,b,c,6,1.5f);
                for(int j=0;j<3;j++)for(int k=0;k<2;k++)
                    circle(g,b.getX()+13+5*k,b.getY()+15+5*j,1.3f,muted);
                text(g,{298,b.getY(),39,41},S(index<state.split?"PRE":"POST"),13,muted);
                fill(g,{346,b.getY()+9,4,23},c,2);
                text(g,{361,b.getY(),122,41},p.model().name,20,p.enabled?ink:muted,J::centredLeft);
                lamp(g,509,b.getCentreY(),c,p.enabled,5.3f);
            }
            if(drop==i)outline(g,b.expanded(1),accent,6,2);
        }
        if(!state.count){
            text(g,{270,333,262,42},"Build your chain",22,ink);
            text(g,{270,374,262,27},"Choose PRE or POST, then",17,muted,J::centred,false);
            text(g,{270,400,262,27},"click a pedal to add it.",17,muted,J::centred,false);
        }
        text(g,{263,708,275,38},full?"Full   /   12 pedals":"Drag to move   /   LED to bypass",16,muted);
        renderPedal(g);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        auto p=local(e);int over=-1;
        for(int i=0;i<Pedal::types;++i)if(library(i).contains(p))over=i;
        int r=rowAt(p);
        if(over!=hoverLib||r!=hoverRow){hoverLib=over;hoverRow=r;repaint();}
        setMouseCursor(over>=0||r>=0||p.getDistanceFrom({750,542})<40?
                       juce::MouseCursor::PointingHandCursor:juce::MouseCursor::NormalCursor);
    }
    void mouseExit(const juce::MouseEvent&)override{hoverLib=hoverRow=-1;repaint();}
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        drag=drop=-1;auto p=local(e);
        for(int i=0;i<Pedal::types;i++)if(library(i).contains(p)){add(Pedal::Type(i));return;}
        if(p.getDistanceFrom({750,542})<40){action(Power);return;}
        int r=rowAt(p);if(r<0||r==state.split)return;
        selected=indexFor(r);update();
        if(p.x>488)action(Power);else drag=selected;
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(drag<0||e.getDistanceFromDragStart()<4)return;
        drop=rowAt(local(e));repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        if(drag>=0&&drop>=0&&rowAt(local(e))==drop&&revision==rack.revision()){
            const bool after=drop==state.split?drag<state.split:drop>state.split;
            const int dest=drop-(after?1:0);
            if(state.move(drag,dest,after)){selected=dest;publish();}
        }
        drag=drop=-1;repaint();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k==juce::KeyPress::escapeKey){if(drag>=0){drag=drop=-1;repaint();}else action(Close);}
        else if(k==juce::KeyPress::spaceKey)action(Power);
        else if(k==juce::KeyPress::deleteKey||k==juce::KeyPress::backspaceKey)action(Remove);
        else if(k==juce::KeyPress::upKey)action(Earlier);
        else if(k==juce::KeyPress::downKey)action(Later);
        else return false;
        return true;
    }
};
}
