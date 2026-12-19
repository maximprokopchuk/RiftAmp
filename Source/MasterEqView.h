#pragma once
#include "MasterEq.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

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
    enum Action { Analyse, Freeze, Reset, Power, Close, Eq, Comp, Pick, Active=Pick+6, Shape, Dynamic, ResetOne, total };
    static C rgb(unsigned c){return C(0xff000000u|c);}
    inline static const C bg=rgb(0x121518),ink=rgb(0xf6f5f2),dim=rgb(0x9ca7b1),
        accent=rgb(0xffab68),edge=rgb(0x363c42),panel=rgb(0x1b1f23),cyan=rgb(0x7dc7e8);
    inline static const C colours[]{rgb(0xff8877),rgb(0xffbe61),rgb(0xd2dd76),rgb(0x61d7b4),rgb(0x7ebcff),rgb(0xc9a2ff)};
    inline static const Box plot{65,140,857,260};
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
    static float xpos(float f){return plot.getX()+plot.getWidth()*std::log10(f/20.f)/3;}
    static float frequency(float x){return 20*std::pow(1000.f,(x-plot.getX())/plot.getWidth());}
    static float ypos(float db){return plot.getCentreY()-db*plot.getHeight()/36;}
    static float level(float y){return 36*(plot.getCentreY()-y)/plot.getHeight();}
    static float specY(float db){return plot.getY()+std::clamp(-db/90,0.f,1.f)*plot.getHeight();}
    static S signedDb(float v){return (v>.049f?"+":S())+S(std::abs(v)<.05f?0.f:v,1)+" dB";}
    class ActionButton final : public juce::TextButton {
    public:
        C highlight=accent;
        bool on=false;
        void paintButton(G& g,bool hovered,bool pressed)override{
            const auto b=getLocalBounds().toFloat().reduced(1);
            const auto h=float(getHeight());
            const bool focus=hovered||hasKeyboardFocus(false);
            fill(g,b,on?highlight:pressed?edge.brighter(.3f):focus?edge:rgb(0x23282d));
            edgeBox(g,b,on?highlight:focus?dim:edge);
            label(g,b,getButtonText(),h*.44f,on?bg:isEnabled()?ink:dim);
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
    std::array<float,9> meters{};
    ActionButton buttons[total];
    Dial knobs[8];
    Point local(const juce::MouseEvent& e)const{return (e.position-Point{ox,oy})/scale;}
    juce::Rectangle<int> scaled(Box b)const{return (b*scale).translated(ox,oy).toNearestInt();}
    C bandColour(int i)const{return colours[multiband?2*i:i];}
    int index()const{return multiband?lane:selected;}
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
        float near=20;int id=-1;
        for(int i=0;i<6;i++)if(auto d=node(i).getDistanceFrom(p);d<near){near=d;id=i;}
        return id;
    }
    void configureKnobs(){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        auto bind=[&](int i,S title,float value,float lo,float hi,float step,float centre,float def,S unit,C c){
            auto& k=knobs[i];
            k.colour=c;k.setName(title);k.setTooltip(title+"   /   Double-click to reset");
            k.setRange(lo,hi,step);
            if(centre>lo&&centre<hi)k.setSkewFactorFromMidPoint(centre);else k.setSkewFactor(1);
            k.setTextValueSuffix(unit);k.setDoubleClickReturnValue(true,def);
            k.setValue(value,juce::dontSendNotification);
        };
        const auto c=bandColour(index());
        if(!multiband){
            const auto init=State{}.bands[selected];
            bind(0,"Frequency",b.frequency,20,20000,1,630,init.frequency," Hz",c);
            bind(1,"Gain",b.gain,-18,18,.1f,0,0," dB",c);
            bind(2,"Q",b.q,.3f,10,.01f,1.3f,init.q,"",c);
            bind(3,"Threshold",b.threshold,-72,0,.1f,-36,init.threshold," dB",accent);
            bind(4,"Range",b.range,-12,12,.1f,0,0," dB",accent);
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
        buttons[Analyse].on=listen;buttons[Freeze].on=hold;
        buttons[Freeze].setEnabled(listen);
        buttons[Power].on=state.enabled;
        buttons[Power].setButtonText(state.enabled?"EQ on":"EQ off");
        buttons[Eq].on=!multiband;buttons[Comp].on=multiband;
        buttons[Comp].setButtonText(state.compressor?"Multiband on":"Multiband");
        for(int i=0;i<6;i++){
            const char* names[]={"Low","Mid","High"};
            auto& btn=buttons[Pick+i];
            btn.setVisible(!multiband||i<3);
            btn.highlight=colours[multiband&&i<3?2*i:i];
            btn.on=index()==i;
            btn.setButtonText(multiband&&i<3?S(names[i]):S(i+1));
        }
        const char* labels[]={"Bell","Low shelf","High shelf"};
        buttons[Shape].setVisible(!multiband);
        buttons[Shape].setButtonText(labels[b.shape]);
        buttons[Dynamic].on=multiband?state.compressor:b.range!=0;
        buttons[Dynamic].setButtonText(multiband?"Compressor":"Dynamic");
        buttons[Active].on=multiband?l.active:b.active;
        buttons[Active].highlight=bandColour(index());
        buttons[Active].setButtonText(buttons[Active].on?"Band on":"Band off");
        configureKnobs();repaint();
    }
    void pull(){
        seen=eq.revision();state=eq.snapshot();drag=-1;controls();
    }
    void publish(){
        if(!eq.set(state)){pull();return;}
        seen=eq.revision();controls();if(changed)changed();
    }
    void edit(int i,float v){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        float* eqFields[]={&b.frequency,&b.gain,&b.q,&b.threshold,&b.range,&b.attack,&b.release,&state.trim};
        float* compFields[]={&state.low,&state.high,&l.threshold,&l.ratio,&l.attack,&l.release,&l.makeup,&state.trim};
        *(multiband?compFields:eqFields)[i]=v;
        publish();
    }
    void capture(){
        eq.spectrum.enable(isVisible()&&listen&&!hold);
        if(!listen)hasDisplay=false;
    }
    void action(int a){
        auto& b=state.bands[selected];auto& l=state.lanes[lane];
        if(a==Close){setVisible(false);return;}
        if(a==Analyse||a==Freeze){
            if(a==Analyse){listen=!listen;hold=false;}else hold=!hold;
            capture();controls();return;
        }
        if(a==Eq||a==Comp){multiband=a==Comp;drag=-1;resized();controls();return;}
        if(a>=Pick&&a<Pick+6){(multiband?lane:selected)=a-Pick;controls();return;}
        if(a==Power)state.enabled=!state.enabled;
        if(a==Reset)state=State{};
        if(a==ResetOne){if(multiband)l=State{}.lanes[lane];else b=State{}.bands[selected];}
        if(a==Active){auto& flag=multiband?l.active:b.active;flag=!flag;}
        if(a==Shape)b.shape=State::Shape((int(b.shape)+1)%3);
        if(a==Dynamic){
            if(multiband)state.compressor=!state.compressor;
            else b.range=b.range==0?-6.f:0.f;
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
        eq_detail::Kernel stages[6],dynamic[6];
        bool active=false;
        const float rate=eq.sampleRate();
        for(int i=0;i<6;i++){
            const auto& b=state.bands[i];
            stages[i].design(rate,b.frequency,b.q,b.active?b.gain:0,b.shape);
            dynamic[i].design(rate,b.frequency,b.q,b.active?b.gain+meters[i]:0,b.shape);
            active|=std::abs(meters[i])>.08f;
        }
        Path totalCurve,chosen,moving;
        for(int i=0;i<=380;++i){
            const float x=plot.getX()+plot.getWidth()*i/380.f;
            const float f=frequency(x);if(f>=rate*.5f)break;
            const double w=std::tan(pi*f/rate);
            double sum=1,now=1,solo=1;
            for(int j=0;j<6;j++){
                double p=stages[j].response(w);
                sum*=p;now*=dynamic[j].response(w);
                if(j==selected)solo=p;
            }
            auto add=[&](Path& path,double p){
                const float y=ypos(10*float(std::log10(p)));
                if(!i)path.startNewSubPath(x,y);else path.lineTo(x,y);
            };
            add(totalCurve,sum);add(chosen,solo);add(moving,now);
        }
        auto c=colours[selected];
        stroke(g,chosen,c.withAlpha(.67f),1.2f);
        chosen.lineTo(chosen.getCurrentPosition().x,ypos(0));chosen.lineTo(plot.getX(),ypos(0));chosen.closeSubPath();
        g.setColour(c.withAlpha(.115f));g.fillPath(chosen);
        stroke(g,totalCurve,ink.withAlpha(active?.54f:1.f),2.6f);
        if(active)stroke(g,moving,ink,2.7f);
    }
    void drawGrid(G& g){
        fill(g,{20,87,950,360},rgb(0x0d1013),12);edgeBox(g,{20,87,950,360},edge,12);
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
            if(n==1||n==2||n==5)label(g,{x-29,408,58,26},f<1000?S(f):S(f/1000)+"k",16,dim);
        }
        label(g,{25,96,44,25},"dB",15,dim);
        label(g,{913,96,53,25},"dBFS",15,dim);
        dot(g,{105,109},4,cyan);label(g,{117,96,68,25},"Before",16,cyan,J::centredLeft);
        dot(g,{203,109},4,accent);label(g,{215,96,71,25},"After",16,accent,J::centredLeft);
        const auto& b=state.bands[selected];
        auto desc=multiband?hz(state.low)+"     /     "+hz(state.high):
                      hz(b.frequency)+"      "+signedDb(b.gain)+"      Q "+S(b.q,2);
        label(g,{303,94,384,29},desc,19,bandColour(index()));
        label(g,{689,96,210,25},!listen?"Spectrum off":hold?"Frozen":!hasDisplay?"Waiting for audio":"8K FFT     "+S(eq.sampleRate()/1000,1)+" kHz",16,dim,J::centredRight);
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
            const char* names[]={"LOW","MID","HIGH"};
            for(int i=0;i<3;i++){
                const auto c=bandColour(i);
                Box b{x[i],plot.getY(),x[i+1]-x[i],plot.getHeight()};
                fill(g,b,c.withAlpha(lane==i?.1f:.026f),0);
                if(i){
                    g.setColour(c);g.drawLine(x[i],plot.getY(),x[i],plot.getBottom(),2);
                    fill(g,{x[i]-7,253,14,34},c,5);
                    g.setColour(bg);g.drawLine(x[i]-2,261,x[i]-2,279);g.drawLine(x[i]+2,261,x[i]+2,279);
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
                auto p=node(i);const auto& b=state.bands[i];const auto c=b.active?colours[i]:dim;
                if(b.active&&b.range!=0){
                    const float y=std::clamp(ypos(b.gain+b.range),plot.getY(),plot.getBottom());
                    g.setColour(c);g.drawLine(p.x,p.y,p.x,y,2);g.drawLine(p.x-5,y,p.x+5,y,2);
                }
                if(i==selected)dot(g,p,20,c.withAlpha(.24f));
                dot(g,p,i==selected?15:13,bg);dot(g,p,i==selected?13:11,c);
                label(g,{p.x-10,p.y-11,20,22},S(i+1),17,bg);
            };
            for(int i=0;i<6;i++)if(i!=selected)nodeIcon(i);
            nodeIcon(selected);
        }
    }
    void timerCallback()override{refresh();}
public:
    std::function<void()> changed;
    explicit MasterEqView(MasterEq& processor):eq(processor){
        setComponentID("masterEq");setWantsKeyboardFocus(true);
        const char* ids[]={"Analyzer","Freeze","Reset","Power","Close","Equalizer","Multiband",
                            "Band 1","Band 2","Band 3","Band 4","Band 5","Band 6","Active","Shape","Dynamic","Reset band"};
        for(int i=0;i<total;++i){
            auto& b=buttons[i];addAndMakeVisible(b);b.setComponentID(ids[i]);b.setButtonText(ids[i]);
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            b.onClick=[this,i]{action(i);};
        }
        for(int i=0;i<8;i++){
            auto& k=knobs[i];addAndMakeVisible(k);k.setComponentID("knob"+S(i));
            k.onValueChange=[this,i]{edit(i,float(knobs[i].getValue()));};
        }
        buttons[Analyse].highlight=cyan;buttons[Freeze].highlight=cyan;
        pull();
    }
    void open(){
        pull();setVisible(true);toFront(true);capture();startTimerHz(24);
        if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        capture();
        if(isVisible())startTimerHz(24);
        else{stopTimer();drag=-1;hold=false;hasDisplay=false;}
    }
    ~MasterEqView()override{stopTimer();eq.spectrum.enable(false);}
    void refresh(){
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
        for(int i=0;i<9;i++){
            const float m=eq.meter(i);
            if(std::abs(m-meters[i])>.015f||(m==0&&meters[i]!=0)){meters[i]=m;update=true;}
        }
        if(update)repaint();
    }
    void resized()override{
        scale=std::min(getWidth()/990.f,getHeight()/768.f);ox=(getWidth()-scale*990)/2;oy=(getHeight()-scale*768)/2;
        const Box bounds[]{
            {367,23,126,40},{502,23,98,40},{609,23,90,40},{708,23,145,40},{862,23,106,40},
            {21,463,155,42},{184,463,161,42}
        };
        for(int i=0;i<=Comp;i++)buttons[i].setBounds(scaled(bounds[i]));
        for(int i=0;i<6;i++){
            const float span=multiband?157:78.5f;
            buttons[Pick+i].setBounds(scaled({360+i*span,463,span-7,42}));
        }
        buttons[ResetOne].setBounds(scaled({839,463,129,42}));
        buttons[Active].setBounds(scaled({35,532,125,37}));
        buttons[Shape].setBounds(scaled({169,532,145,37}));
        buttons[Dynamic].setBounds(scaled({multiband?169.f:323.f,532,153,37}));
        for(int i=0;i<8;++i){
            auto& k=knobs[i];
            k.setBounds(scaled({36.f+116.5f*i,585,102,142}));
            k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,juce::roundToInt(101*scale),juce::roundToInt(28*scale));
        }
    }
    void paint(G& g)override{
        g.fillAll(bg);g.addTransform(juce::AffineTransform::scale(scale).translated(ox,oy));
        g.setColour(accent);for(int i=0;i<3;i++)g.drawLine(25+i*10.f,54,37+i*10.f,30,6);
        label(g,{75,16,270,54},"Master EQ",36,ink,J::centredLeft);
        drawGrid(g);
        fill(g,{21,520,947,227},panel,10);edgeBox(g,{21,520,947,227},edge,10);
        const auto c=bandColour(index());const float change=meters[multiband?6+lane:selected];
        label(g,{483,532,162,37},multiband?"GAIN REDUCTION":"DYNAMIC GAIN",15,dim,J::centredRight,true,.06f);
        fill(g,{663,547,192,8},bg,4);
        const float width=std::clamp(change,-12.f,12.f)*8;
        fill(g,{759+std::min(width,0.f),547,std::abs(width),8},c,4);
        g.setColour(dim);g.drawLine(759,543,759,559);
        label(g,{861,532,87,37},signedDb(change),19,c,J::centredRight);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        setMouseCursor(hit(local(e))>=0?(multiband?juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::DraggingHandCursor):juce::MouseCursor::NormalCursor);
    }
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        const auto p=local(e);drag=hit(p);
        if(multiband&&plot.contains(p))lane=p.x<xpos(state.low)?0:p.x<xpos(state.high)?1:2;
        if(!multiband&&drag>=0)selected=drag;
        if(drag>=0&&e.getNumberOfClicks()>1){
            if(multiband)(drag==0?state.low:state.high)=drag==0?160.f:2400.f;
            else state.bands[selected].gain=0;
            drag=-1;publish();return;
        }
        controls();
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(drag<0||eq.revision()!=seen)return;
        const auto p=local(e);
        const auto f=std::round(frequency(std::clamp(p.x,plot.getX(),plot.getRight())));
        if(multiband){
            if(!drag)state.low=std::clamp(f,40.f,600.f);else state.high=std::clamp(f,800.f,10000.f);
        }else{
            auto& b=state.bands[selected];
            if(!e.mods.isShiftDown())b.frequency=std::clamp(f,20.f,20000.f);
            b.gain=std::clamp(std::round(level(p.y)*10)/10,-18.f,18.f);
        }
        publish();
    }
    void mouseUp(const juce::MouseEvent&)override{drag=-1;}
    void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& wheel)override{
        const int i=hit(local(e));
        if(multiband||i<0)return;
        selected=i;auto& b=state.bands[selected];b.q=std::clamp(b.q*std::exp(wheel.deltaY),.3f,10.f);publish();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k==juce::KeyPress::escapeKey)action(Close);
        else if(k==juce::KeyPress::spaceKey)action(Power);
        else if(k==juce::KeyPress::rightKey)action(Pick+(index()+1)%(multiband?3:6));
        else if(k==juce::KeyPress::leftKey)action(Pick+(index()+(multiband?2:5))%(multiband?3:6));
        else return false;
        return true;
    }
};
}
