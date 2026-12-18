#pragma once
#include "PowerParameters.h"
#include "Theme.h"

namespace rift {
// All indicator and control geometry shares a uniformly scaled design space.
class PowerView final : public juce::Component,private juce::Timer {
    using Bank=PowerParameters;
    using Box=juce::Rectangle<float>;
    using Pt=juce::Point<float>;
    using G=juce::Graphics;
    using C=juce::Colour;
    using S=juce::String;
    using Param=juce::RangedAudioParameter;
    static constexpr float width=960,height=674;
    struct Palette {
        C accent,text,sub,line,panel,inset,card;
    } p;
    static Box centred(float x,float y,float w,float h){return {x-w/2,y-h/2,w,h};}
    static void rect(G& g,Box b,C colour,float radius=0){
        g.setColour(colour);g.fillRoundedRectangle(b,radius);
    }
    static void line(G& g,float x,float y,float u,float v,C colour,float thick=1){
        g.setColour(colour);g.drawLine(x,y,u,v,thick);
    }
    static void disc(G& g,float x,float y,float r,C colour){
        g.setColour(colour);g.fillEllipse(centred(x,y,r*2,r*2));
    }
    static void text(G& g,Box b,const S& value,float size,C colour,bool heavy=true,
                     int align=juce::Justification::centredLeft,float tracking=.01f){
        g.setColour(colour);
        g.setFont(juce::Font(juce::FontOptions(size,heavy?juce::Font::bold:juce::Font::plain))
                    .withExtraKerningFactor(tracking));
        g.drawFittedText(value,b.toNearestInt(),juce::Justification(align),1,.8f);
    }
    static void wash(G& g,float x,float y,float radius,C col){
        g.setGradientFill(juce::ColourGradient(col,x,y,col.withAlpha(0.f),x+radius,y,true));
        g.fillEllipse(centred(x,y,2*radius,2*radius));
    }
    struct Key final:juce::TextButton {
        Palette pal;
        bool primary=false;
        void paintButton(G& g,bool over,bool pressed)override{
            const bool active=getToggleState();
            auto r=getLocalBounds().toFloat();
            const auto ink=primary?pal.inset:active?pal.accent:pal.text;
            const auto bg=primary?pal.accent:active?pal.accent.withAlpha(.13f):pal.card;
            rect(g,r,bg.interpolatedWith(ink,pressed?.25f:over?.12f:0.f),6);
            g.setColour(hasKeyboardFocus(false)?pal.text:active||primary?pal.accent:pal.line);
            g.drawRoundedRectangle(r.reduced(.8f),6,1.3f);
            PowerView::text(g,r,getButtonText(),r.getHeight()*.42f,ink,true,juce::Justification::centred);
        }
    };
    struct Strip final:juce::Slider {
        Palette pal;
        void paint(G& g)override{
            auto b=getLocalBounds().toFloat();
            float t=float(valueToProportionOfLength(getValue()));
            const float y=b.getCentreY(),r=b.getHeight()*.21f;
            float x=r+t*(b.getWidth()-2*r);
            auto ink=pal.accent;
            rect(g,{r,y-r*.29f,b.getWidth()-r*2,r*.58f},pal.line,3);
            rect(g,{r,y-r*.29f,x-r,r*.58f},ink,3);
            disc(g,x,y,r,pal.text);
            if(isMouseOverOrDragging()||hasKeyboardFocus(false)){
                g.setColour(ink);g.drawEllipse(centred(x,y,r*2.7f,r*2.7f),1.6f);
            }
        }
    };
    Processor& proc;
    Bank& bank;
    Key tabs[2],done,reset,buttons[6];
    Strip sliders[9];
    std::array<std::unique_ptr<juce::SliderParameterAttachment>,9> links;
    int page=0,stamp=-1,drag=-1;
    Pt grab;
    bool nam=false,dual=false,disabled=false;
    int lastHead=-1,lastCab=-1;
    std::array<float,Bank::Count> previous{};
    float lastMix=-1;
    float scale()const{return juce::jmax(.01f,juce::jmin((getWidth()-18.f)/width,(getHeight()-14.f)/height));}
    Pt origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Pt local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    juce::Rectangle<int> pixels(Box b)const{return (b*scale()+origin()).toNearestInt();}
    static void put(Param* v,float x){
        v->beginChangeGesture();v->setValueNotifyingHost(v->convertTo0to1(x));v->endChangeGesture();
    }
    void select(int option){
        if(page){
            if(option<3)put(proc.pars[rift::cabType],float(option));
            put(bank.values[Bank::Voice],float(option<3?0:option-2));
        }else put(bank.values[Bank::Tube],float(option));
        refresh(true);
    }
    void restorePage(){
        if(page){
            bank.reset(true,Bank::Voice,Bank::Voice+1);bank.reset(true,Bank::DynPos);
            auto* control=proc.pars[rift::mic];
            put(control,control->convertFrom0to1(control->getDefaultValue()));
        }else{
            bank.reset(true,Bank::Tube,Bank::Tube+1);
            bank.reset(true,Bank::Sag,Bank::DynPos);
        }
        refresh(true);
    }
    void refresh(bool force){
        const int head=proc.ampModel->getIndex(),cab=int(proc.read(rift::cabType));
        const auto mix=proc.read(rift::mic);
        const bool off=!proc.enabledBlock(page?Route::Cabinet:Route::Amplifier);
        if(stamp!=proc.rig.revision.load()){
            stamp=proc.rig.revision.load();
            auto state=proc.rig.setup();
            nam=state.nam;dual=state.dual;force=true;
        }
        bool changed=force||head!=lastHead||cab!=lastCab||mix!=lastMix||disabled!=off;
        for(int i=0;i<Bank::Count;++i){
            const auto v=bank.read(i);
            if(previous[i]!=v){previous[i]=v;changed=true;}
        }
        if(!changed)return;
        lastHead=head;lastCab=cab;lastMix=mix;disabled=off;
        int choice=page?(previous[Bank::Voice]==0?cab:int(previous[Bank::Voice])+2):int(previous[Bank::Tube]);
        for(int i=0;i<6;++i)buttons[i].setToggleState(i==choice,juce::dontSendNotification);
        for(int i=0;i<9;++i)sliders[i].setValue(i==8?mix:previous[Bank::Sag+i],juce::dontSendNotification);
        repaint();
    }
    void timerCallback()override{refresh(false);}
    void finishDrag(){
        if(drag<0)return;
        bank.values[Bank::DynPos+drag]->endChangeGesture();
        bank.values[Bank::DynDist+drag]->endChangeGesture();
        drag=-1;
    }
    Pt capsule(int i)const{
        float x=246+(i?1:-1)*(24+1.54f*bank.read(Bank::DynPos+i));
        float y=271+4.4f*(bank.read(Bank::DynDist+i)-2.f);
        return {x,y};
    }
    int hit(Pt pos)const{
        if(page)for(int i=0;i<2;++i){
            const auto c=capsule(i);
            if(Box(c.x-23,c.y-24,46,133).contains(pos))return i;
        }
        return -1;
    }
    void screw(G& g,float x,float y)const{
        disc(g,x,y,8,C(0xff030406));disc(g,x,y,6,C(0xff45494d));disc(g,x,y,4.7f,C(0xff282d31));
        line(g,x-3,y+3,x+3,y-3,C(0xff0a0a0a),2);
    }
    void tube(G& g,float x,float y,C light,int family,float bias,float sag)const{
        G::ScopedSaveState save(g);
        g.addTransform(juce::AffineTransform::translation(x,y));
        const float radius=family==3?77.f:family==2?72.f:63.f;
        wash(g,0,-94,124,light.withAlpha(.11f));
        // Tapered glass, inner plate, cathode wires and the heater.
        const C steel(0xff727878),dark(0xff181b1e);
        juce::Path glass;
        glass.startNewSubPath(-59,40);
        glass.cubicTo(-59,22,-radius,12,-radius,-26);
        glass.lineTo(-radius,-201);
        glass.cubicTo(-radius,-238,-26,-228,-9,-242);
        glass.quadraticTo(0,-253,9,-242);
        glass.cubicTo(26,-228,radius,-238,radius,-201);
        glass.lineTo(radius,-26);glass.cubicTo(radius,12,59,22,59,40);glass.closeSubPath();
        juce::ColourGradient surround(steel.withAlpha(.56f),-radius,0,C(0xff383c3e),radius,0,false);
        surround.addColour(.11,C(0xff252729));surround.addColour(.42,C(0xff0a0b0c));
        surround.addColour(.78,C(0xff1a1b1b));surround.addColour(.94,C(0xff55585c));
        g.setGradientFill(surround);g.fillPath(glass);
        g.setColour(C(0xff939999));g.strokePath(glass,juce::PathStrokeType(1.7f));
        for(float dx:{-38.f,-17.f,17.f,38.f}){
            line(g,dx,-204,dx,35,C(0xff94918b),4);
            line(g,dx+2,-200,dx+2,35,dark,2);
        }
        rect(g,{-43,-179,86,158},C(0xff121315),4);
        for(float j:{-184.f,-23.f}){
            rect(g,{-51,j,102,7},steel,3);rect(g,{-49,j,97,2},C(0xffbebbb0),1);
        }
        for(float dx:{-29.f,14.f}){
            rect(g,{dx,-174,16,148},C(0xff373a39),2);
            for(int j=0;j<13;++j)
                line(g,dx,-166+j*11,dx+16,-166+j*11,C(0xff161819),3);
        }
        wash(g,0,-41,94,light.withAlpha(.23f+.028f*bias));
        wash(g,0,-175,54,light.withAlpha(.22f));
        for(float dx:{-6.f,6.f}){
            line(g,dx,-198,dx,-8,light.withAlpha(.36f),6);
            line(g,dx,-198,dx,-8,light,2.4f);
        }
        for(int i=0;i<21;++i)line(g,-14,-169+7*i,14,-165+7*i,light.withAlpha(.8f),1.5f);
        wash(g,0,-17,48,light.withAlpha(.56f));
        for(float dx:{-23.f,0.f,23.f}){
            wash(g,dx,1,25,light.withAlpha(.42f+sag*.028f));
            line(g,dx-6,9,dx,-9,light,3);line(g,dx,-9,dx+6,9,light,3);
        }
        rect(g,{-radius+6,-210,5,205},C(0x61fafafa),2);
        rect(g,{-radius+14,-203,2,127},C(0x61fafafa),1);
        rect(g,{radius-13,-196,3,111},C(0x45fafafa),1);
        rect(g,{-62,26,124,52},C(0xff111315),8);rect(g,{-62,29,124,5},steel,1);
        line(g,-57,75,57,75,C(0xff67696a),2);
        text(g,{-55,37,110,34},family?PowerSettings::tubes[family]:"RIFT",24,p.text,true,juce::Justification::centred,.14f);
    }
    void speaker(G& g)const{
        const float x=246,y=319;
        auto ring=[&](float r,C col,float thickness){
            g.setColour(col);g.drawEllipse(centred(x,y,2*r,2*r),thickness);
        };
        disc(g,x,y,186,C(0xff000001));
        ring(181,C(0xff404349),4);ring(176,C(0xff17191c),7);
        ring(170,C(0xff616468),2);
        for(int i=0;i<8;i++){
            const float theta=juce::MathConstants<float>::pi*(i+.5f)*.25f;
            screw(g,x+177*std::sin(theta),y+177*std::cos(theta));
        }
        for(int i=0;i<9;++i)ring(143+2.6f*i,i%2?C(0xff212326):C(0xff383b40),2.6f);
        juce::ColourGradient cone(C(0xff0a0a0b),x,y,C(0xff444749),x+148,y,true);
        cone.addColour(.41,C(0xff202325));cone.addColour(.82,C(0xff393c40));
        g.setGradientFill(cone);g.fillEllipse(centred(x,y,286,286));
        for(int i=0;i<33;++i)ring(62+i*2.4f,C(0x45040404),1);
        ring(60,C(0xff080808),5);
        g.setGradientFill(juce::ColourGradient(C(0xff505357),x-14,y-28,C(0xff0b0c0d),x+19,y+45,true));
        g.fillEllipse(centred(x,y,116,116));
        wash(g,x,y,184,p.accent.withAlpha(.06f));
        for(int i=0;i<2;++i){
            const C col=i?p.text:p.accent;
            auto tip=capsule(i);
            float pos=tip.x,top=tip.y;
            line(g,pos,255,pos,449,col.withAlpha(.3f));
            line(g,i?270:68,top,i?424:222,top,col.withAlpha(.38f));
            for(int j=0;j<=10;++j)line(g,pos-4,271+j*16.72f,pos+4,271+j*16.72f,col.withAlpha(.45f));
            const float w=i?19.f:15.f;
            const C dark(0xff090b0f);
            rect(g,{pos-w-2,top+14,2*w+6,109},C(0x88000000),9);
            line(g,pos,top+67,pos,560,dark,10);line(g,pos-2,top+67,pos-2,560,C(0xff3d4143),2);
            g.setGradientFill(juce::ColourGradient(C(0xff787d82),pos-w,0,dark,pos+w,0,false));
            g.fillRoundedRectangle(pos-w,top+14,2*w,96,7);
            rect(g,{pos-w-2,top+17,2*w+4,i?51.f:32.f},C(0xff121316),4);
            for(int j=0;j<(i?11:7);++j)line(g,pos-w,top+22+4*j,pos+w,top+22+4*j,C(0xff66696c),1.4f);
            if(i)for(float k:{-14.f,0.f,14.f})line(g,pos+k,top+20,pos+k,top+68,C(0xffafb0ac),2);
            rect(g,{pos-w,top+(i?73:55),w*2,4},col,2);
            rect(g,{pos-w+1,top+97,2*w-2,5},dark,2);
            disc(g,pos,top,23,dark);disc(g,pos,top,20,col);disc(g,pos,top,17,drag==i?col:dark);
            text(g,centred(pos,top,33,32),i?"R":"D",21,drag==i?dark:col,true,juce::Justification::centred);
        }
    }
public:
    PowerView(Processor& processor,Bank& controls):proc(processor),bank(controls){
        setComponentID("powerView");setWantsKeyboardFocus(true);
        auto setup=[&](Key& key,S name,S id){
            key.setComponentID(id);key.setButtonText(name);addAndMakeVisible(key);
            key.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        };
        setup(tabs[0],"Power amp","powerPage");setup(tabs[1],"Cabinet","micPage");
        setup(done,"Done","closePower");setup(reset,"Reset page","resetPower");
        done.primary=true;
        for(int i=0;i<2;++i)tabs[i].onClick=[this,i]{open(i);};
        done.onClick=[this]{setVisible(false);};reset.onClick=[this]{restorePage();};
        for(int i=0;i<6;++i){
            setup(buttons[i],"","powerOption"+S(i));
            buttons[i].onClick=[this,i]{select(i);};
        }
        for(int i=0;i<9;++i){
            auto& s=sliders[i];s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
            auto* v=i==8?proc.pars[rift::mic]:bank.values[Bank::Sag+i];
            s.setTitle(v->getName(64));s.setComponentID(v->getParameterID());
            addAndMakeVisible(s);
            links[i]=std::make_unique<juce::SliderParameterAttachment>(*v,s);
            s.setDoubleClickReturnValue(true,v->convertFrom0to1(v->getDefaultValue()));
        }
        applyTheme(proc.palette());
    }
    ~PowerView()override{stopTimer();finishDrag();}
    void applyTheme(const Theme& theme){
        p={theme.accent,theme.text,theme.tint(0xffb5ada4),theme.tint(0xff47433e),
           theme.tint(0xff1b1918),theme.tint(0xff0d0e0e),theme.tint(0xff2a2725)};
        for(auto* key:{&tabs[0],&tabs[1],&done,&reset})key->pal=p;
        for(auto& key:buttons)key.pal=p;
        for(auto& slider:sliders)slider.pal=p;
        repaint();
    }
    void open(int tab=0){
        finishDrag();page=tab==1?1:0;
        for(int i=0;i<2;++i)tabs[i].setToggleState(page==i,juce::dontSendNotification);
        for(int i=0;i<6;++i){
            buttons[i].setVisible(page||i<4);
            if(!page&&i>=4)continue;
            buttons[i].setButtonText(page?(i<3?cabs[i]:PowerSettings::voices[i-2]):PowerSettings::tubes[i]);
        }
        for(int i=0;i<9;++i)sliders[i].setVisible(page?i>=4:i<4);
        refresh(true);resized();setVisible(true);toFront(false);
        if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        if(isVisible())startTimerHz(20);else{stopTimer();finishDrag();}
    }
    void resized()override{
        tabs[0].setBounds(pixels({342,28,143,46}));tabs[1].setBounds(pixels({491,28,140,46}));
        done.setBounds(pixels({818,28,108,46}));reset.setBounds(pixels({780,608,146,42}));
        for(int i=0;i<6;++i)
            buttons[i].setBounds(pixels(page?Box(494+146.f*(i%3),147+52.f*(i/3),139,44):
                                             Box(494+i*109.5f,147,102,46)));
        for(int i=0;i<4;++i){
            sliders[i].setBounds(pixels({494,287+i*82.f,431,36}));
            sliders[4+i].setBounds(pixels({494+(i/2)*221.f,320+(i%2)*107.f,209,38}));
        }
        sliders[8].setBounds(pixels({494,523,431,36}));
    }
    void mouseMove(const juce::MouseEvent& e)override{
        setMouseCursor(hit(local(e))>=0?juce::MouseCursor::DraggingHandCursor:juce::MouseCursor::NormalCursor);
    }
    void mouseDown(const juce::MouseEvent& e)override{
        finishDrag();
        auto pt=local(e);drag=hit(pt);
        if(drag<0)return;
        grab=pt-capsule(drag);
        bank.values[Bank::DynPos+drag]->beginChangeGesture();
        bank.values[Bank::DynDist+drag]->beginChangeGesture();
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(drag<0)return;
        auto pt=local(e)-grab;
        float offset=(pt.x-246)*(drag?1.f:-1.f)-24;
        auto* x=bank.values[Bank::DynPos+drag];auto* y=bank.values[Bank::DynDist+drag];
        x->setValueNotifyingHost(x->convertTo0to1(juce::jlimit(0.f,100.f,offset/1.54f)));
        y->setValueNotifyingHost(y->convertTo0to1(juce::jlimit(2.f,40.f,2+(pt.y-271)/4.4f)));
        refresh(true);
    }
    void mouseUp(const juce::MouseEvent&)override{finishDrag();repaint();}
    bool keyPressed(const juce::KeyPress& key)override{
        if(key!=juce::KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void paint(G& g)override{
        using J=juce::Justification;
        g.fillAll(C(0xd9070708));g.addTransform(juce::AffineTransform::scale(scale()).translated(origin()));
        rect(g,{0,0,width,height},p.panel,18);
        g.setColour(p.line);g.drawRoundedRectangle({1,1,width-2,height-2},17,2);
        text(g,{34,19,285,58},"POWER / MICS",33,p.text,true,J::centredLeft,.045f);
        line(g,1,95,959,95,p.line);
        rect(g,{32,114,428,455},p.inset,12);
        S hint;
        if(!page){
            text(g,{494,106,431,38},"OUTPUT TUBES",18,p.accent,true,J::centredLeft,.1f);
            const int family=int(previous[Bank::Tube]);
            const char* info[]={"Original power section of the selected amp.","Earlier breakup and more upper mids.",
                                "Full low mids and softer presence.","Firm bass and increased clean headroom."};
            text(g,{494,199,430,36},info[family],19,p.sub,false);
            for(int i=0;i<4;++i){
                const float y=250+i*82.f;
                const char* hints[]={"Supply compression","Asymmetric clipping","Speaker low end","Pick attack"};
                text(g,{494,y,148,34},Bank::labels[Bank::Sag+i],23,p.text);
                text(g,{644,y+1,205,32},hints[i],17,p.sub,false);
                text(g,{850,y,76,34},S(previous[Bank::Sag+i],1),24,p.accent,true,J::centredRight);
            }
            for(int j=0;j<21;++j){
                rect(g,{58.f+18*j,139,10,37},p.card,5);
                rect(g,{60.f+18*j,141,7,33},C(0xff030304),4);
            }
            for(float x:{140.f,351.f})tube(g,x,436,p.accent,family,previous[Bank::Bias],previous[Bank::Sag]);
            text(g,{61,526,370,29},S(lastHead>=0&&lastHead<headCount?headNames[lastHead]:"RIFT").toUpperCase(),
                 19,p.text,true,J::centred,.15f);
            hint=nam?"NAM is active. Select a native amp to hear these controls.":
                 disabled?"The amp is bypassed. Enable it in the chain to hear these controls.":
                 "Stock tubes and all four controls at 5.0 restore the original power stage.";
        }else{
            speaker(g);
            rect(g,{33,520,426,48},p.inset,8);
            text(g,{52,526,389,35},"Drag each mic across the cone or down for distance.",17,p.text,false,J::centred);
            text(g,{494,106,431,38},"SPEAKER CABINET",18,p.accent,true,J::centredLeft,.1f);
            for(int i=0;i<2;i++){
                float y=259+i*107.f;
                text(g,{494,y,250,27},i?"R    RIBBON":"D    DYNAMIC",19,i?p.text:p.accent,true,J::centredLeft,.07f);
                for(int j=0;j<2;++j){
                    float x=494+221.f*j;
                    text(g,{x,y+30,106,29},j?"Distance":"Position",18,p.sub,false);
                    const auto value=previous[(j?Bank::DynDist:Bank::DynPos)+i];
                    text(g,{x+94,y+30,114,29},S(value,1)+(j?" cm":" %"),19,p.text,true,J::centredRight);
                }
            }
            text(g,{494,483,260,32},"RIBBON BLEND",18,p.accent,true,J::centredLeft,.1f);
            text(g,{804,483,123,32},S(10*lastMix,0)+" %",22,p.text,true,J::centredRight);
            hint=dual?"Dual cab is active. Turn it off in Cab / IR to use these mic positions.":
                 disabled?"The cabinet is bypassed. Switch it on in Cab / IR to hear changes.":
                 "Position runs from dust cap to rim. A longer distance delays that mic.";
        }
        line(g,1,589,959,589,p.line);
        text(g,{34,605,724,46},hint,19,p.sub,false);
    }
};
}
