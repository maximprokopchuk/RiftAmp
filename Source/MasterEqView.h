#pragma once
#include "MasterEq.h"
#include "UiLanguage.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace rift {
class MasterEqView final : public juce::Component, private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Point=juce::Point<float>;
    using G=juce::Graphics;
    using C=juce::Colour;
    using S=juce::String;
    using Path=juce::Path;
    using J=juce::Justification;
    using State=MasterEqState;
    static constexpr int bands=State::bandCount,curves=State::curveCount;
    enum Action { Analyse, Freeze, Reset, Power, Close, Eq, Comp, Graphic, Dynamics,
                  Points, Draw, Undo, Redo, Clear, Delete, Example, Language, Pick,
                  Active=Pick+bands+curves, Shape, Dynamic, ResetOne, total };
    static C rgb(unsigned c){return C(0xff000000u|c);}
    inline static const C bg=rgb(0x121518),ink=rgb(0xf6f5f2),dim=rgb(0x9ca7b1),
        accent=rgb(0xffab68),edge=rgb(0x363c42),panel=rgb(0x1b1f23),cyan=rgb(0x7dc7e8);
    inline static const C colours[]{rgb(0xff8877),rgb(0xffbe61),rgb(0xd2dd76),rgb(0x61d7b4),rgb(0x7ebcff),rgb(0xc9a2ff),
        rgb(0xff91ce),rgb(0x80e7fb),rgb(0xffbd91),rgb(0xbcabff),rgb(0xa6dbff),rgb(0x89eda5),
        rgb(0xb394ff),rgb(0xff93ad),rgb(0x6ce1ca),rgb(0xffd073)};
    Box plot{65,140,857,260};
    float plotReduction=0;
    static void label(G& g,Box b,S s,float size,C c,int align=J::centred,bool bold=true,float space=0){
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain))
                           .withExtraKerningFactor(space));
        g.drawFittedText(s,b.toNearestInt(),J(align),1,.8f);
    }
    static void fill(G& g,Box b,C c,float r=6){
        g.setColour(c);g.fillRoundedRectangle(b,r);
    }
    static void edgeBox(G& g,Box b,C c,float r=6,float w=1){
        g.setColour(c);g.drawRoundedRectangle(b,r,w);
    }
    static void dot(G& g,Point p,float r,C c){
        g.setColour(c);g.fillEllipse(p.x-r,p.y-r,2*r,2*r);
    }
    static void stroke(G& g,const Path& p,C c,float width){
        g.setColour(c);g.strokePath(p,juce::PathStrokeType(width,juce::PathStrokeType::curved,
                                                               juce::PathStrokeType::rounded));
    }
    static S hz(float f){return f>=1000?S(f*.001f,2)+" kHz":S(juce::roundToInt(f))+" Hz";}
    float xpos(float f)const{return plot.getX()+plot.getWidth()*std::log10(f/20.f)/3;}
    float frequency(float x)const{return 20*std::pow(1000.f,(x-plot.getX())/plot.getWidth());}
    float ypos(float db)const{return plot.getCentreY()-db*plot.getHeight()/36;}
    float level(float y)const{return 36*(plot.getCentreY()-y)/plot.getHeight();}
    float specY(float db)const{return plot.getY()+std::clamp(-db/90,0.f,1.f)*plot.getHeight();}
    static S signedDb(float v){return (v>.049f?"+":S())+S(std::abs(v)<.05f?0.f:v,1)+" dB";}
    class ActionButton final : public juce::TextButton {
    public:
        C highlight=accent;
        bool on=false,link=false;
        void paintButton(G& g,bool hovered,bool pressed)override{
            const auto b=getLocalBounds().toFloat().reduced(1);
            const auto h=float(getHeight());
            const bool focus=hovered||hasKeyboardFocus(false);
            fill(g,b,on?highlight:pressed?edge.brighter(.3f):focus?edge:rgb(0x23282d));
            edgeBox(g,b,on?highlight:focus?dim:link?cyan.withAlpha(.6f):edge);
            const C text=on?bg:!isEnabled()?dim:link?cyan:ink;
            if(link){
                const auto x=b.getRight()-h*.39f,y=b.getCentreY(),r=h*.13f;
                Path arrow;arrow.startNewSubPath(x-r*.5f,y-r);arrow.lineTo(x+r*.5f,y);arrow.lineTo(x-r*.5f,y+r);
                stroke(g,arrow,text,h*.055f);
            }
            label(g,link?b.withTrimmedRight(h*.5f):b,getButtonText(),h*.44f,text);
        }
    };
    class Dial final : public juce::Slider {
    public:
        C colour=accent;
        explicit Dial(){
            setSliderStyle(RotaryVerticalDrag);
            setMouseDragSensitivity(195);
            setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
            setColour(textBoxTextColourId,ink);
            setColour(textBoxBackgroundColourId,bg);
            setColour(textBoxOutlineColourId,edge);
            setColour(textBoxHighlightColourId,accent.withAlpha(.42f));
        }
        void paint(G& g)override{
            float scale=getWidth()/102.f;
            g.addTransform(juce::AffineTransform::scale(scale));
            const Point centre{51,70};
            label(g,{0,0,102,24},getName(),17,ink);
            auto ring=[&](float proportion,C c){
                Path p;p.addCentredArc(51,70,37,37,0,-2.36f,-2.36f+proportion*4.72f,true);
                stroke(g,p,c,4);
            };
            const float p=float(valueToProportionOfLength(getValue()));
            ring(1,rgb(0x3f454a));ring(p,colour);
            dot(g,centre.translated(0,3),32,bg);
            g.setGradientFill(juce::ColourGradient(rgb(0x565e65),48,40,bg,53,102,false));
            g.fillEllipse(20,39,62,62);
            g.setGradientFill(juce::ColourGradient(rgb(0x393e43),51,43,rgb(0x1e2226),52,98,false));
            g.fillEllipse(22,41,58,58);
            for(int i=0;i<20;i++){
                float angle=i*pi*.1f;
                g.setColour(bg.withAlpha(.55f));
                g.drawLine({centre.getPointOnCircumference(25,angle),centre.getPointOnCircumference(28,angle)},1.4f);
            }
            const float angle=-2.36f+4.72f*p;
            g.setColour(ink);
            g.drawLine({centre.getPointOnCircumference(12,angle),centre.getPointOnCircumference(27,angle)},3.8f);
            if(hasKeyboardFocus(false))edgeBox(g,{2,1,98,106},colour);
        }
    };
    MasterEq& eq;
    State state;
    MasterSpectrum::Frame fresh,display;
    int seen=-1,selected=2,lane=0,drag=-1;
    bool multiband=false,listen=true,hold=false,hasDisplay=false;
    float scale=1,ox=0,oy=0;
    std::array<float,bands+3> meters{};
    bool compact=false,dragRecorded=false,pen=false,writing=false,dynamics=false,sliding=false,ru=false;
    int curve=-1,joint=-1;
    EqInk inkStroke;
    // The processor uses zero range for bypass. Keep the last nonzero
    // setting in the editor, scoped to this patch and its edit history.
    using Ranges=std::array<float,bands>;
    Ranges bypassedRanges{};
    struct Edit {State data;int band,stroke;Ranges bypassed;};
    std::vector<Edit> undo,redo;
    S notice;
    using Bank=eq_detail::ContourBank;
    Bank::Gains fitted{};
    float fitRate=0;
    S tr(const char* en,const char* other)const{return S::fromUTF8(ru?other:en);}
    Point anchor(int j)const{
        auto& c=state.curves[curve];auto p=c.points[j];
        return {plot.getX()+plot.getWidth()*p.x,ypos(std::clamp(p.db*c.amount,-18.f,18.f))};
    }
    float xUnit(float x)const{return std::clamp((x-plot.getX())/plot.getWidth(),0.f,1.f);}
    void cancelDrag(){dragRecorded=writing=false;joint=drag=-1;}
    void beginEdit(){
        if(undo.size()>=48)undo.erase(undo.begin());
        undo.push_back({state,selected,curve,bypassedRanges});redo.clear();notice={};
    }
    void history(bool forward){
        auto& from=forward?redo:undo;
        if(from.empty())return;
        (forward?undo:redo).push_back({state,selected,curve,bypassedRanges});
        const auto& edit=from.back();
        state=edit.data;selected=edit.band;curve=edit.stroke;bypassedRanges=edit.bypassed;
        from.pop_back();cancelDrag();notice={};publish();
    }
    int freeStroke()const{
        for(int i=0;i<curves;++i)if(!state.curves[i].size)return i;
        return -1;
    }
    int freeBand()const{
        for(int i=0;i<bands;++i)if(!state.visible(i))return i;
        return -1;
    }
    void chooseFirst(){
        curve=-1;selected=0;
        for(int i=0;i<bands;++i)if(state.visible(i)){selected=i;return;}
        for(int i=0;i<curves;++i)if(state.curves[i].size){curve=i;return;}
    }
    void example(){
        state.placed={};state.bands=State{}.bands;state.curves={};
        const float settings[][3]={{85,4,1.08f},{218,-6.2f,1.65f},{870,3.8f,1.1f},{3600,-4.7f,2.1f}};
        for(int i=0;i<4;i++){
            const auto* v=settings[i];state.bands[i]={v[0],v[1],v[2]};state.placed[i]=true;
        }
        auto& c=state.curves[0];c.size=7;
        c.points={{{.643f,0},{.715f,.8f},{.802f,2.1f},{.85f,5.8f},{.89f,3.7f},{.954f,-2},{.993f,-2.5f}}};
        if(dynamics)state.bands[1].range=-3;
        selected=1;curve=-1;pen=false;
    }

    ActionButton buttons[total];
    Dial knobs[8];
    Point local(const juce::MouseEvent& e)const{return (e.position-Point{ox,oy})/scale;}
    juce::Rectangle<int> scaled(Box b)const{return (b*scale).translated(ox,oy).toNearestInt();}
    C bandColour(int i)const{return colours[multiband?2*i:i];}
    int index()const{return multiband?lane:curve>=0?bands+curve:selected;}
    Point node(int i)const{
        auto& b=state.bands[i];return {xpos(b.frequency),ypos(b.gain)};
    }
    int hit(Point p)const{
        if(!plot.expanded(18).contains(p))return -1;
        if(multiband){
            if(std::abs(p.x-xpos(state.low))<16)return 0;
            if(std::abs(p.x-xpos(state.high))<16)return 1;
            return -1;
        }
        float near=18;int id=-1;
        for(int i=0;i<bands;i++)if(state.visible(i)){
            const float d=node(i).getDistanceFrom(p);
            if(d<near||(d==near&&i==selected)){near=d;id=i;}
        }
        return id;
    }
    void configureKnobs(){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        auto bind=[&](int i,S title,float value,float lo,float hi,double step,float centre,float def,S unit,C c){
            auto& k=knobs[i];
            k.colour=c;
            if(ru){
                const char* names[]={"Частота","Усиление","Q","Порог","Диапазон","Атака","Спад","Выход"};
                const char* comp[]={"Низ","Верх","Порог","Сжатие","Атака","Спад","Усиление","Выход"};
                title=S::fromUTF8((multiband?comp:names)[i]);
                if(i==0&&curve>=0&&!multiband)title=S::fromUTF8("Сила");
            }
            k.setName(title);k.setTooltip(title+tr("  /  Double-click to reset","  /  Двойной щелчок для сброса"));
            k.setRange(lo,hi,step);
            if(centre>lo&&centre<hi)k.setSkewFactorFromMidPoint(centre);else k.setSkewFactor(1);
            k.setTextValueSuffix(unit);k.setDoubleClickReturnValue(true,def);
            k.setValue(value,juce::dontSendNotification);
        };
        const auto c=bandColour(index());
        if(!multiband&&curve>=0){
            bind(0,"Amount",state.curves[curve].amount*100,0,200,1,100,100," %",c);
        }else if(!multiband){
            const auto init=State{}.bands[selected];
            bind(0,"Frequency",b.frequency,20,20000,1,630,init.frequency," Hz",c);
            bind(1,"Gain",b.gain,-18,18,.1f,0,0," dB",c);
            bind(2,"Q",b.q,.3f,10,.01f,1.3f,init.q,"",c);
            bind(3,"Threshold",b.threshold,-72,0,.1f,-36,init.threshold," dB",accent);
            // The centre detent must be exactly zero for dynamics bypass.
            bind(4,"Range",b.range,-12,12,.1,0,0," dB",accent);
            bind(5,"Attack",b.attack,.5f,200,.5f,15,init.attack," ms",accent);
            bind(6,"Release",b.release,15,1500,1,180,init.release," ms",accent);
        }else{
            const auto init=State{}.lanes[lane];
            bind(0,"Low split",state.low,40,600,1,160,160," Hz",colours[0]);
            bind(1,"High split",state.high,800,10000,1,2400,2400," Hz",colours[4]);
            bind(2,"Threshold",l.threshold,-72,0,.1f,-36,init.threshold," dB",c);
            bind(3,"Ratio",l.ratio,1,20,.1f,4,init.ratio,":1",c);
            bind(4,"Attack",l.attack,.5f,200,.5f,15,init.attack," ms",c);
            bind(5,"Release",l.release,15,1500,1,180,init.release," ms",c);
            bind(6,"Makeup",l.makeup,-12,12,.1f,0,0," dB",c);
        }
        bind(7,"Output",state.trim,-24,12,.1f,0,0," dB",ink);
    }
    void controls(){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        const bool stroke=!multiband&&curve>=0,point=!multiband&&!stroke&&state.visible(selected);
        bool any=false;
        for(int i=0;i<bands;++i)any|=state.visible(i);
        for(auto& c:state.curves)any|=c.size!=0;
        auto& btn=buttons;
        btn[Analyse].on=listen;btn[Freeze].on=hold;btn[Freeze].setEnabled(listen);
        btn[Power].on=state.enabled;
        btn[Power].setButtonText(state.enabled?tr("EQ on","EQ вкл."):tr("EQ off","EQ выкл."));
        btn[Eq].on=!multiband&&!dynamics;btn[Dynamics].on=!multiband&&dynamics;
        btn[Comp].on=multiband;btn[Graphic].setEnabled(bool(showGraphic));
        btn[Draw].on=pen;btn[Points].on=!pen;
        btn[Undo].setEnabled(!undo.empty());btn[Redo].setEnabled(!redo.empty());
        btn[Delete].setEnabled(point||stroke);
        for(int i:{Draw,Points,Clear,Delete,Example})btn[i].setVisible(!multiband);
        btn[Clear].setEnabled(any);
        for(int i=0;i<bands+curves;++i){
            auto& key=btn[Pick+i];
            key.setVisible(multiband?i<3:(i<bands?state.visible(i):state.curves[i-bands].size!=0));
            if(!key.isVisible())continue;
            const auto group=i==0?tr("Low","Низ"):i==1?tr("Mid","Середина"):tr("High","Верх");
            key.highlight=bandColour(i);
            key.on=index()==i;
            key.setButtonText(multiband?group:i<bands?S(i+1):tr("C","К")+S(i-bands+1));
        }
        btn[Shape].setVisible(point);
        btn[Shape].setButtonText(b.shape==State::Bell?tr("Bell","Колокол"):b.shape==State::LowShelf?
                                 tr("Low shelf","Низкая полка"):tr("High shelf","Высокая полка"));
        btn[Dynamic].on=multiband?state.compressor:b.range!=0;
        btn[Dynamic].setVisible(point||multiband);
        btn[Dynamic].setButtonText(multiband?tr("Compressor","Компрессор"):
            (b.range!=0?tr("Dynamics on","Динамика вкл."):tr("Dynamics off","Динамика выкл.")));
        btn[Dynamic].setTooltip(multiband?tr("Switch the three-band compressor on or off.","Включить или выключить трёхполосный компрессор."):
            tr("Switch dynamics for this band. The last range is kept.","Включить или выключить динамику этой полосы с сохранением диапазона."));
        btn[Active].on=multiband?l.active:stroke?state.curves[curve].active:b.active;
        btn[Active].setVisible(multiband||stroke||point);
        btn[ResetOne].setVisible(multiband||point);
        btn[Active].highlight=bandColour(index());
        btn[Active].setButtonText(stroke?(btn[Active].on?tr("Curve on","Кривая вкл."):tr("Curve off","Кривая выкл.")):
                                    (btn[Active].on?tr("Band on","Полоса вкл."):tr("Band off","Полоса выкл.")));
        for(int i=0;i<8;i++)knobs[i].setVisible(i==7||multiband||(stroke&&i==0)||(point&&(i<3||dynamics)));
        configureKnobs();
        const bool fit=multiband||(curve<0&&dynamics);
        if(compact!=fit){compact=fit;resized();}
        repaint();
    }
    void pull(){
        const int version=eq.revision();
        state=eq.snapshot();
        if(version!=seen){
            undo.clear();redo.clear();bypassedRanges={};chooseFirst();
            dynamics=std::any_of(state.bands.begin(),state.bands.end(),[](auto& b){return b.range!=0;});
        }
        seen=version;cancelDrag();fitRate=0;controls();
    }
    void publish(){
        if(!eq.set(state)){pull();return;}
        seen=eq.revision();fitRate=0;controls();if(changed)changed();
    }
    void edit(int i,float v){
        if(!sliding)beginEdit();
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        float* eqFields[]={&b.frequency,&b.gain,&b.q,&b.threshold,&b.range,&b.attack,&b.release,&state.trim};
        float* compFields[]={&state.low,&state.high,&l.threshold,&l.ratio,&l.attack,&l.release,&l.makeup,&state.trim};
        if(!multiband&&curve>=0&&i==0)state.curves[curve].amount=v*.01f;
        else{
            if(!multiband&&i==4)bypassedRanges[selected]=0;
            *(multiband?compFields:eqFields)[i]=v;
            if(!multiband&&(i==1||i==4)&&b.gain==0&&b.range==0)state.placed[selected]=true;
        }
        publish();
    }
    void capture(){
        eq.spectrum.enable(isVisible()&&listen&&!hold);
        if(!listen)hasDisplay=false;
    }
    void action(int a){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        cancelDrag();notice={};
        if(a==Close||a==Graphic){setVisible(false);if(a==Graphic&&showGraphic)showGraphic();return;}
        if(a==Language){ru=!ru;if(languageChanged)languageChanged(ru);captions();controls();return;}
        if(a==Analyse||a==Freeze){
            if(a==Analyse){listen=!listen;hold=false;}else hold=!hold;
            capture();controls();return;
        }
        if(a==Undo||a==Redo){history(a==Redo);return;}
        if(a==Eq||a==Comp||a==Dynamics){
            const bool old=multiband;
            multiband=a==Comp;pen=false;dynamics=a==Dynamics;
            if(dynamics&&curve>=0)chooseFirst();
            if(old!=multiband)resized();
            controls();return;
        }
        if(a==Draw||a==Points){pen=a==Draw;controls();return;}
        if(a>=Pick&&a<Pick+bands+curves){
            int id=a-Pick;
            if(multiband)lane=id;
            else{
                pen=false;
                if(id<bands){curve=-1;selected=id;if(state.bands[id].range!=0)dynamics=true;}
                else curve=id-bands;
            }
            controls();return;
        }
        beginEdit();
        if(a==Reset||a==Clear||a==Example)bypassedRanges={};
        if((a==Delete&&curve<0)||(a==ResetOne&&!multiband))bypassedRanges[selected]=0;
        if(a==Example)example();
        if(a==Power)state.enabled=!state.enabled;
        if(a==Reset){state=State{};chooseFirst();dynamics=pen=multiband=false;resized();}
        if(a==Clear){state.placed={};state.bands=State{}.bands;state.curves={};chooseFirst();}
        if(a==Delete){
            if(curve>=0)state.curves[curve]={};
            else {state.placed[selected]=false;b=State{}.bands[selected];}
            chooseFirst();
        }
        if(a==ResetOne){if(multiband)l=State{}.lanes[lane];else {b=State{}.bands[selected];state.placed[selected]=true;}}
        if(a==Active){
            auto& flag=multiband?l.active:curve>=0?state.curves[curve].active:b.active;flag=!flag;
        }
        if(a==Shape)b.shape=State::Shape((int(b.shape)+1)%3);
        if(a==Dynamic){
            if(multiband)state.compressor=!state.compressor;
            else{
                // Legacy bands may have no placement flag and zero static gain.
                // Keep the node selectable when its dynamic range is bypassed.
                if(b.gain==0)state.placed[selected]=true;
                auto& saved=bypassedRanges[selected];
                if(b.range!=0){saved=b.range;b.range=0;}
                else b.range=saved!=0?saved:-6.f;
                dynamics=true;
            }
        }
        publish();
    }
    void drawSpectrum(G& g,const std::array<float,MasterSpectrum::bins>& db,bool output){
        Path trace;
        const float k=MasterSpectrum::size/display.rate;
        float previous=0;
        for(int i=0;i<=550;i++){
            const float x=plot.getX()+plot.getWidth()*i/550.f;
            const float pos=frequency(x)*k;
            if(pos>=MasterSpectrum::bins-1)break;
            int bin=int(pos);
            float peak=mix(db[bin],db[bin+1],pos-bin);
            for(int j=i?int(previous)+1:bin+1;j<=bin;++j)peak=std::max(peak,db[j]);
            previous=pos;
            if(!i)trace.startNewSubPath(x,specY(peak));else trace.lineTo(x,specY(peak));
        }
        const C c=output?accent:cyan;
        stroke(g,trace,c.withAlpha(output?.9f:.74f),output?1.8f:1.35f);
        trace.lineTo(trace.getCurrentPosition().x,plot.getBottom());trace.lineTo(plot.getBottomLeft());trace.closeSubPath();
        g.setGradientFill(juce::ColourGradient(c.withAlpha(output?.53f:.29f),0,plot.getY(),c.withAlpha(.015f),0,plot.getBottom(),false));
        g.fillPath(trace);
    }
    void drawResponse(G& g){
        using Kernel=eq_detail::Kernel;
        Kernel stages[bands],dynamic[bands];
        bool active=false;
        const float rate=eq.sampleRate();
        if(rate!=fitRate){fitted=Bank::fit(state,rate);fitRate=rate;}
        Bank::Grid grid(rate);
        Kernel filters[Bank::n];
        for(int i=0;i<Bank::n;++i)if(fitted[i]!=0)filters[i]=grid.design(i,fitted[i]);
        for(int i=0;i<bands;i++){
            const auto& b=state.bands[i];
            if(!state.visible(i)||!b.active)continue;
            const float m=meters[MasterEq::bandMeter(i)];
            stages[i].design(rate,b.frequency,b.q,b.gain,b.shape);
            dynamic[i].design(rate,b.frequency,b.q,b.gain+m,b.shape);
            active|=std::abs(m)>.08f;
        }
        Path totalCurve,moving,layer[bands+curves];
        for(int i=0;i<=420;++i){
            const float x=plot.getX()+plot.getWidth()*i/420.f;
            const float f=frequency(x);if(f>=rate*.5f)break;
            const double w=std::tan(pi*f/rate);
            auto add=[&](Path& path,float db){
                const float y=ypos(std::clamp(db,-72.f,72.f));
                if(!i)path.startNewSubPath(x,y);else path.lineTo(x,y);
            };
            double sum=0,now=0;
            for(int j=0;j<bands;j++){
                if(!state.visible(j)||!state.bands[j].active)continue;
                double db=10*std::log10(stages[j].response(w));
                sum+=db;now+=10*std::log10(dynamic[j].response(w));
                add(layer[j],float(db));
            }
            for(int j=0;j<curves;++j){
                auto& c=state.curves[j];
                if(c.active&&c.size)add(layer[bands+j],c.at(i/420.f));
            }
            double inkDb=0;
            for(int j=0;j<Bank::n;++j)if(fitted[j]!=0)inkDb+=10*std::log10(filters[j].response(w));
            add(totalCurve,float(sum+inkDb));add(moving,float(now+inkDb));
        }
        for(int i=0;i<bands+curves;++i){
            auto& line=layer[i];if(line.isEmpty())continue;
            const bool focus=index()==i;
            stroke(g,line,colours[i].withAlpha(focus?.95f:.77f),focus?2.f:1.55f);
            line.lineTo(line.getCurrentPosition().x,ypos(0));line.lineTo(plot.getX(),ypos(0));line.closeSubPath();
            g.setColour(colours[i].withAlpha(focus?.16f:.055f));g.fillPath(line);
        }
        stroke(g,totalCurve,ink.withAlpha(active?.54f:1.f),2.6f);
        if(active)stroke(g,moving,ink,2.7f);
        if(writing){
            Path line;
            for(int j=inkStroke.left;j<=inkStroke.right;++j){
                Point p{plot.getX()+plot.getWidth()*j/EqInk::resolution,ypos(inkStroke.db[j])};
                if(j==inkStroke.left)line.startNewSubPath(p);else line.lineTo(p);
            }
            stroke(g,line,colours[bands+std::max(0,freeStroke())],3);
        }
    }
    void drawGrid(G& g){
        const Box frame{20,113,950,337-plotReduction};
        fill(g,frame,rgb(0x0d1013),12);edgeBox(g,frame,edge,12);
        for(int db=-18;db<=18;db+=6){
            const auto y=ypos(float(db));
            label(g,{22,y-11,39,22},(db>0?"+":S())+S(db),15,dim);
            label(g,{927,y-11,40,22},S((db-18)*5/2),15,dim);
            g.setColour(db?rgb(0x23282d):rgb(0x454b50));
            g.drawLine(plot.getX(),y,plot.getRight(),y);
        }
        for(int scaleHz:{10,100,1000,10000})for(int n=1;n<10;n++){
            int f=scaleHz*n;
            if(f<20||f>20000)continue;
            const auto x=xpos(float(f));
            g.setColour(rgb(0x2d3338).withAlpha(n==1||n==2||n==5?.9f:.4f));
            g.drawLine(x,plot.getY(),x,plot.getBottom());
            if(n==1||n==2||n==5)label(g,{x-29,plot.getBottom()+8,58,26},f<1000?S(f):S(f/1000)+"k",16,dim);
        }
        label(g,{18,115,45,19},"dB",13,dim);
        label(g,{920,115,51,19},"dBFS",13,dim);
        {
            G::ScopedSaveState save(g);g.reduceClipRegion(plot.toNearestInt());
            if(listen&&hasDisplay){drawSpectrum(g,display.before,false);drawSpectrum(g,display.after,true);}
            if(!multiband)drawResponse(g);
            if(eq.sampleRate()<40000){
                const auto x=xpos(eq.sampleRate()*.5f);
                fill(g,{x,plot.getY(),plot.getRight()-x,plot.getHeight()},bg.withAlpha(.82f),0);
            }
        }
        if(multiband){
            const float x[]{plot.getX(),xpos(state.low),xpos(state.high),plot.getRight()};
            const S names[]={tr("LOW","НИЗ"),tr("MID","СЕРЕДИНА"),tr("HIGH","ВЕРХ")};
            for(int i=0;i<3;i++){
                const auto c=bandColour(i);
                Box b{x[i],plot.getY(),x[i+1]-x[i],plot.getHeight()};
                fill(g,b,c.withAlpha(lane==i?.1f:.026f),0);
                if(i){
                    g.setColour(c);g.drawLine(x[i],plot.getY(),x[i],plot.getBottom(),2);
                    const float y=plot.getCentreY();
                    fill(g,{x[i]-7,y-17,14,34},c,5);
                    g.setColour(bg);g.drawLine(x[i]-2,y-9,x[i]-2,y+9);g.drawLine(x[i]+2,y-9,x[i]+2,y+9);
                }
                if(b.getWidth()>70){
                    label(g,{x[i]+2,151,b.getWidth()-4,25},names[i],16,c);
                    label(g,{x[i]+2,177,b.getWidth()-4,30},signedDb(meters[6+i]),22,ink);
                    fill(g,{x[i]+17,215,b.getWidth()-34,5},edge);
                    fill(g,{x[i]+17,215,(b.getWidth()-34)*std::min(1.f,-meters[6+i]/18),5},c);
                }
            }
        }else{
            auto nodeIcon=[&](int i){
                if(!state.visible(i))return;
                auto p=node(i);const auto& b=state.bands[i];const auto c=b.active?colours[i]:dim;
                if(b.active&&b.range!=0){
                    const float y=std::clamp(ypos(b.gain+b.range),plot.getY(),plot.getBottom());
                    g.setColour(c);g.drawLine(p.x,p.y,p.x,y,2);g.drawLine(p.x-5,y,p.x+5,y,2);
                }
                if(i==index())dot(g,p,20,c.withAlpha(.24f));
                dot(g,p,i==index()?15:13,bg);dot(g,p,i==index()?13:11,c);
                label(g,{p.x-10,p.y-11,20,22},S(i+1),17,bg);
            };
            for(int i=0;i<bands;i++)if(i!=index())nodeIcon(i);
            if(curve<0)nodeIcon(selected);
            if(curve>=0&&!pen){
                for(int j=0;j<state.curves[curve].size;++j){
                    auto pt=anchor(j);dot(g,pt,7,bg);dot(g,pt,5,colours[index()]);dot(g,pt,3,ink);
                }
            }
        }
    }
    void timerCallback()override{refresh();}
public:
    std::function<bool()> fromChain,splitActive;
    bool splitShown=true;
    std::function<void()> changed,showGraphic;
    std::function<void(bool)> languageChanged;
    explicit MasterEqView(MasterEq& processor):eq(processor){
        setComponentID("masterEq");setWantsKeyboardFocus(true);
        const char* ids[]={"Analyzer","Freeze","Reset","Power","Close","Equalizer","Multiband",
                            "Graphic","Dynamic EQ","Points","Draw","Undo","Redo","Clear","Delete","Example","Language"};
        const char* tail[]={"Active","Shape","Dynamic","Reset band"};
        for(int i=0;i<total;++i){
            auto& b=buttons[i];addAndMakeVisible(b);
            S id=i<Pick?S(ids[i]):i>=Active?S(tail[i-Active]):i<Pick+bands?
                "Band "+S(i-Pick+1):"Curve "+S(i-Pick-bands+1);
            b.setComponentID(id);b.setButtonText(id);b.setTitle(id);
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            b.onClick=[this,i]{action(i);};
        }
        captions();
        for(int i=0;i<8;i++){
            auto& k=knobs[i];addAndMakeVisible(k);k.setComponentID("knob"+S(i));
            k.onDragStart=[this]{beginEdit();sliding=true;};
            k.onDragEnd=[this]{sliding=false;};
            k.onValueChange=[this,i]{edit(i,float(knobs[i].getValue()));};
        }
        buttons[Analyse].highlight=cyan;buttons[Freeze].highlight=cyan;
        buttons[Graphic].link=true;
        pull();
    }
    void open(){
        ru=uiRussian();captions();multiband=false;pen=false;pull();resized();setVisible(true);toFront(true);capture();startTimerHz(24);
        if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        capture();
        if(isVisible())startTimerHz(24);
        else{stopTimer();cancelDrag();hold=false;hasDisplay=false;}
    }
    ~MasterEqView()override{stopTimer();eq.spectrum.enable(false);}
    void refresh(){
        // The global language control remains accessible above the docked EQ.
        if((languageChanged&&ru!=uiRussian())||(splitActive&&splitShown!=splitActive())){ru=uiRussian();captions();controls();repaint();}
        if(seen!=eq.revision())pull();
        bool update=false;
        if(listen&&!hold&&eq.spectrum.read(fresh)){
            const bool reset=!hasDisplay||fresh.epoch!=display.epoch;
            for(int i=0;i<MasterSpectrum::bins;i++){
                auto follow=[&](float old,float value){return reset?value:std::max(value,old-2.f);};
                display.before[i]=follow(display.before[i],fresh.before[i]);
                display.after[i]=follow(display.after[i],fresh.after[i]);
            }
            display.rate=fresh.rate;display.epoch=fresh.epoch;hasDisplay=update=true;
        }
        for(int i=0;i<bands+3;i++){
            const float m=eq.meter(i);
            if(std::abs(m-meters[i])>.015f||(m==0&&meters[i]!=0)){meters[i]=m;update=true;}
        }
        if(update)repaint();
    }
    void resized()override{
        if(getLocalBounds().isEmpty())return;
        // The tab leaves less height than the full chain editor. Resize only
        // the graph so labels, buttons and dials stay legible in both views.
        scale=std::min(getWidth()/990.f,getHeight()/660.f);
        plotReduction=std::clamp(768-getHeight()/scale,0.f,108.f);
        plot.setHeight(260-plotReduction);
        ox=(getWidth()-scale*990)/2;oy=(getHeight()-scale*(768-plotReduction))/2;
        auto place=[&](int a,float x,float y,float w,float h=38){
            if(y>plot.getY())y-=plotReduction;
            buttons[a].setBounds(scaled({x,y,w,h}));
        };
        const bool docked=getY()>0&&languageChanged;
        buttons[Language].setVisible(!docked);
        place(Graphic,244,12,docked?234:199);place(Language,460,12,49);place(Analyse,514,12,90);place(Freeze,607,12,76);
        place(Reset,697,12,76);place(Power,776,12,95);place(Close,876,12,94);
        place(Eq,20,62,169);place(Dynamics,192,62,144);place(Comp,339,62,153);
        place(Points,508,62,78);place(Draw,589,62,90);place(Undo,695,62,88);place(Redo,786,62,94);place(Clear,883,62,87);
        for(int i=0;i<bands+curves;i++){
            if(multiband)place(Pick+i,22.f+i*156.f,465,150);
            else place(Pick+i,22.f+i*46.f+(i>=bands?12.f:0.f),465,43);
        }
        place(Example,780,465,93);place(Delete,879,465,91);
        place(ResetOne,834,532,117);place(Active,35,532,125);
        place(Shape,165,532,140);place(Dynamic,multiband?165.f:310.f,532,150);
        for(int i=0;i<8;++i){
            auto& k=knobs[i];
            const bool narrow=multiband||(curve<0&&dynamics);
            k.setBounds(scaled({narrow?36.f+116.5f*i:i==7?852.f:36.f+145*i,585-plotReduction,102,142}));
            k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,juce::roundToInt(101*scale),juce::roundToInt(28*scale));
        }
    }
    void paint(G& g)override{
        g.fillAll(bg);g.addTransform(juce::AffineTransform::scale(scale).translated(ox,oy));
        g.setColour(accent);for(int i=0;i<3;i++)g.drawLine(25+i*10.f,44,37+i*10.f,20,6);
        label(g,{71,4,166,30},tr("Master EQ","Мастер EQ"),27,ink,J::centredLeft);
        label(g,{71,33,166,20},splitShown?tr("Mixed output · A + B","Общий выход · A + B"):tr("Main output","Общий выход"),16,dim,J::centredLeft);
        drawGrid(g);
        if(notice.isNotEmpty()){
            fill(g,{162,148,665,38},panel);label(g,{167,148,655,38},notice,18,accent);
        }else if(!state.enabled){
            label(g,{295,114,400,24},tr("Bypassed   /   Click EQ off to listen","Обход   /   Нажми «EQ выкл.» для прослушивания"),15,accent);
        }
        g.addTransform(juce::AffineTransform::translation(0,-plotReduction));
        fill(g,{21,520,947,227},panel,10);edgeBox(g,{21,520,947,227},edge,10);
        const bool point=!multiband&&curve<0&&state.visible(selected);
        if(point||multiband){
            const auto c=bandColour(index());
            const float m=meters[multiband?6+lane:MasterEq::bandMeter(selected)];
            if(multiband||dynamics){
                label(g,{465,532,125,37},multiband?tr("Reduction","Сжатие"):tr("Dynamic gain","Динамика"),16,dim);
                fill(g,{598,547,145,8},bg,4);
                const float width=std::clamp(m,-12.f,12.f)*6;
                fill(g,{670+std::min(width,0.f),547,std::abs(width),8},c,4);
                g.setColour(dim);g.drawLine(670,543,670,559);
                label(g,{746,532,81,37},signedDb(m),17,c, J::centredRight);
            }else{
                auto& b=state.bands[selected];
                label(g,{475,532,346,37},hz(b.frequency)+"     "+signedDb(b.gain)+"     Q "+S(b.q,2),19,c);
            }
        }else if(curve>=0){
            label(g,{174,532,750,37},tr("Curve ","Кривая ")+S(curve+1)+
                (pen?tr("    Switch to Points to reshape this stroke","    Для правки штриха выбери «Точки»"):
                     tr("    Drag a white point to reshape this stroke","    Потяни белую точку, чтобы изменить форму")),19,bandColour(index()),J::centredLeft);
        }
        S hint;
        if(!multiband&&(!point||!dynamics)){
            const bool empty=!point&&curve<0;
            const float left=empty?46.f:point?469.f:182.f;
            const float width=827-left;
            if(empty)label(g,{left,535,width,40},pen?tr("Draw a curve","Нарисуй кривую"):
                dynamics?tr("Add a dynamic band","Добавь динамическую полосу"):tr("Add a point","Добавь точку"),25,ink,J::centredLeft);
            hint=pen?tr("Each stroke adds a separate curve. Select C1 to C4 to edit one.",
                        "Каждый штрих создаёт кривую. Для правки выбери К1, К2, К3 или К4."):
                curve>=0?tr("Amount scales this curve. White shows the combined filter response.",
                            "Сила меняет всю кривую. Белая линия показывает суммарный отклик фильтров."):
                dynamics?tr("Click on the graph. Threshold sets the trigger level. Range sets the cut or boost.",
                            "Нажми на график. Порог задаёт уровень срабатывания, диапазон — ослабление или усиление."):
                tr("Click to add. Drag for frequency and gain. Use the wheel for width.",
                   "Нажми для новой точки. Потяни для настройки. Колесо меняет ширину полосы.");
            g.setColour(dim);g.setFont(juce::FontOptions(19.f));
            g.drawFittedText(hint,juce::Rectangle<float>{left,584,width,84}.toNearestInt(),J::centredLeft,3);
        }
        if(!multiband&&curve<0&&!point)
            label(g,{25,465,740,38},tr("12 bands   /   4 drawn curves     •     Try the example or start on the graph",
                 "12 полос   /   4 кривые     •     Выбери пример или начни с пустого графика"),18,dim,J::centredLeft);
        if(multiband||!dynamics){
            const float x=multiband?495.f:point?469.f:curve>=0?182.f:46.f;
            const float y=multiband?465.f:685.f;
            label(g,{x,y, (multiband?960.f:830.f)-x,34},
                  !listen?tr("Spectrum off","Спектр выключен"):hold?tr("Frozen","Спектр на паузе"):
                  !hasDisplay?tr("Waiting for audio","Ожидание сигнала"):tr("Blue  IN     Orange  OUT     White  SUM","Синий  ВХОД     Оранжевый  ВЫХОД     Белый  СУММА"),
                  15,dim,J::centredLeft);
        }
    }
    void captions(){
        const char* english[]={"Analyzer","Freeze","Reset","Power","Done","Parametric","Compressor","A · Graphic EQ","Dynamic EQ",
                               "Points","Draw","Undo","Redo","Clear","Delete","Example","RU"};
        const char* russian[]={"Спектр","Пауза","Сброс","EQ","Готово","Параметрический","Компрессор","A · Графический EQ","Динамический",
                               "Точки","Рисовать","Отменить","Повторить","Очистить","Удалить","Пример","EN"};
        for(int i=0;i<Pick;++i){
            const auto title=i==Close&&fromChain&&fromChain()?tr("< Chain","К цепи"):tr(english[i],russian[i]);
            buttons[i].setButtonText(title);buttons[i].setTitle(title);
        }
        splitShown=!splitActive||splitActive();
        if(!splitShown){
            auto title=tr("Graphic EQ","Графический EQ");
            buttons[Graphic].setButtonText(title);buttons[Graphic].setTitle(title);
        }
        buttons[ResetOne].setButtonText(tr("Reset band","Сброс полосы"));
        buttons[Close].setTooltip(tr("Close Master EQ and keep the changes (Esc)","Закрыть мастер EQ с сохранением правок (Esc)"));
        buttons[Graphic].setTooltip(tr("Open the nine-band EQ on path A only. Master EQ processes the mixed output.",
                                       "Открыть девять полос EQ только для пути A. Мастер EQ обрабатывает общий выход."));
        if(!splitShown)buttons[Graphic].setTooltip(tr("Open the nine-band EQ in the signal chain.","Открыть девятиполосный EQ в цепи."));
        buttons[Reset].setTooltip(tr("Reset the master EQ, compressor and output level.",
                                     "Сбросить мастер EQ, компрессор и уровень выхода."));
        buttons[Clear].setTooltip(tr("Remove all points and curves. Keep compression and output level.",
                                     "Удалить все точки и кривые. Сохранить настройки компрессора и уровень выхода."));
        buttons[Undo].setTooltip(tr("Undo the last Master EQ edit","Отменить последнюю правку мастер EQ"));
        buttons[Redo].setTooltip(tr("Redo the last Master EQ edit","Повторить отменённую правку мастер EQ"));
        buttons[Comp].setTooltip(tr("Adjust the three-band compressor.","Настроить трёхполосный компрессор."));
        buttons[Eq].setTooltip(tr("Edit frequency, gain and Q. Existing dynamic ranges stay active.",
                                  "Частота, усиление и Q. Заданные динамические диапазоны продолжают работать."));
        buttons[Dynamics].setTooltip(tr("Show dynamics. New points react to loud hits with a 6 dB cut.",
                                        "Настройки динамики. Новые точки ослабляют громкие удары до 6 дБ."));
        buttons[Example].setTooltip(tr("Replace the curves with a riff contour. Undo restores them.",
                                      "Заменить точки и кривые примером. Кнопка «Отменить» вернёт их."));
    }
    void mouseMove(const juce::MouseEvent& e)override{
        setMouseCursor(!multiband&&plot.contains(local(e))&&(pen||hit(local(e))<0)?juce::MouseCursor::CrosshairCursor:
            hit(local(e))>=0?(multiband?juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::DraggingHandCursor):juce::MouseCursor::NormalCursor);
    }
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        const auto p=local(e);cancelDrag();notice={};
        if(!multiband&&pen){
            if(!plot.contains(p))return;
            if(freeStroke()<0){notice=tr("All four curves are in use. Delete one to draw again.","Заняты все четыре кривые. Удали одну, чтобы нарисовать новую.");repaint();return;}
            inkStroke.start(xUnit(p.x),level(p.y));writing=true;repaint();return;
        }
        if(!multiband&&curve>=0){
            float d=14;
            for(int j=0;j<state.curves[curve].size;++j)if(anchor(j).getDistanceFrom(p)<d){
                d=anchor(j).getDistanceFrom(p);joint=j;
            }
            if(joint>=0)return;
        }
        drag=hit(p);
        if(multiband&&plot.contains(p))lane=p.x<xpos(state.low)?0:p.x<xpos(state.high)?1:2;
        if(!multiband&&drag<0&&plot.contains(p)){
            int id=freeBand();
            if(id<0){notice=tr("All 12 bands are in use. Delete one to add a point.","Заняты все 12 полос. Удали одну, чтобы добавить точку.");repaint();return;}
            beginEdit();selected=drag=id;curve=-1;state.placed[id]=true;bypassedRanges[id]=0;
            auto& b=state.bands[id];b=State::Band{};b.q=1.35f;
            b.frequency=std::clamp(std::round(frequency(p.x)),20.f,20000.f);
            b.gain=std::clamp(std::round(level(p.y)*10)/10,-18.f,18.f);
            if(dynamics)b.range=-6;
            dragRecorded=true;publish();return;
        }
        if(!multiband&&drag>=0){selected=drag;curve=-1;}
        if(drag>=0&&e.getNumberOfClicks()>1){
            beginEdit();
            if(multiband)(drag==0?state.low:state.high)=drag==0?160.f:2400.f;
            else state.bands[selected].gain=0;
            drag=-1;publish();return;
        }
        controls();
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(eq.revision()!=seen){pull();return;}
        const auto p=local(e);
        const float db=std::clamp(std::round(level(p.y)*10)/10,-18.f,18.f);
        if(writing){inkStroke.line(xUnit(p.x),db);repaint();return;}
        if(drag<0&&joint<0)return;
        if(!dragRecorded){beginEdit();dragRecorded=true;}
        const auto f=std::round(frequency(std::clamp(p.x,plot.getX(),plot.getRight())));
        if(multiband){
            if(!drag)state.low=std::clamp(f,40.f,600.f);else state.high=std::clamp(f,800.f,10000.f);
        }else if(joint>=0){
            auto& c=state.curves[curve];auto& pt=c.points[joint];
            if(c.amount==0)c.amount=1;
            if(!e.mods.isShiftDown())pt.x=std::clamp(xUnit(p.x),joint?c.points[joint-1].x+.0006f:0.f,
                                                     joint+1<c.size?c.points[joint+1].x-.0006f:1.f);
            pt.db=std::clamp(db/c.amount,-18.f,18.f);
        }else{
            auto& b=state.bands[selected];
            if(!e.mods.isShiftDown())b.frequency=std::clamp(f,20.f,20000.f);
            b.gain=db;
        }
        publish();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        if(writing&&eq.revision()==seen){
            mouseDrag(e);
            auto result=inkStroke.finish();
            if(result.size&&result.valid()&&freeStroke()>=0){
                beginEdit();curve=freeStroke();state.curves[curve]=result;publish();
            }
        }
        cancelDrag();repaint();
    }
    void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& wheel)override{
        const int i=hit(local(e));
        if(multiband||pen||i<0)return;
        beginEdit();selected=i;curve=-1;
        auto& b=state.bands[selected];b.q=std::clamp(b.q*std::exp(wheel.deltaY),.3f,10.f);publish();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k==juce::KeyPress::escapeKey){if(writing){cancelDrag();repaint();}else action(Close);}
        else if(k==juce::KeyPress::spaceKey)action(Power);
        else if(k.getModifiers().isCommandDown()&&k.getKeyCode()=='Z')action(k.getModifiers().isShiftDown()?Redo:Undo);
        else if(!multiband&&(k==juce::KeyPress::deleteKey||k==juce::KeyPress::backspaceKey)&&buttons[Delete].isEnabled())action(Delete);
        else if(k==juce::KeyPress::rightKey||k==juce::KeyPress::leftKey){
            const int n=multiband?3:bands+curves;
            for(int step=1;step<=n;++step){
                int id=(index()+n+(k==juce::KeyPress::rightKey?step:-step))%n;
                if(buttons[Pick+id].isVisible()){action(Pick+id);break;}
            }
        }else return false;
        return true;
    }
};
}
