#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

namespace rift::graph {
using Box=juce::Rectangle<float>;
using Point=juce::Point<float>;
using Graphics=juce::Graphics;
using Colour=juce::Colour;
using String=juce::String;
using Path=juce::Path;
using Justify=juce::Justification;

struct Palette {
    Colour base,dark,panel,raised,edge,ink,muted,signal[2];
    void set(const Theme& theme){
        base=theme.background;
        dark=theme.tint(0xff0f0d0d);panel=theme.tint(0xff1e1b1a);
        raised=theme.tint(0xff302a26);edge=theme.tint(0xff504843);
        muted=theme.tint(0xffc2b9ae);ink=theme.text;
        signal[0]=theme.accent;
        signal[1]=theme.accent.getRed()<155?Colour(0xffffb471):Colour(0xff6ee0d1);
    }
};
inline Box centre(Point p,float w,float h){return {p.x-w/2,p.y-h/2,w,h};}
inline void stroke(Graphics& g,const Path& p,float width){
    g.strokePath(p,juce::PathStrokeType(width,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
}
inline void label(Graphics& g,Box b,const String& s,float h,Colour c,int align=Justify::centred,
                  bool bold=true,float spacing=0){
    g.setColour(c);
    g.setFont(juce::Font(juce::FontOptions(h,bold?juce::Font::bold:juce::Font::plain))
                         .withExtraKerningFactor(spacing));
    g.drawFittedText(s,b.toNearestInt(),Justify(align),1,.75f);
}
inline void plate(Graphics& g,Box b,Colour fill,Colour line,float radius,float thickness=1){
    g.setColour(fill);g.fillRoundedRectangle(b,radius);
    g.setColour(line);g.drawRoundedRectangle(b,radius,thickness);
}
class Button final:public juce::TextButton {
public:
    Colour glow;
    Palette palette;
    void paintButton(Graphics& g,bool over,bool down)override{
        const bool on=getToggleState();
        auto b=getLocalBounds().toFloat();
        auto colour=on?glow:palette.raised;
        if(over||down)colour=colour.interpolatedWith(on?palette.ink:glow,down?.32f:.16f);
        const auto rim=hasKeyboardFocus(false)?palette.ink:over||on?glow:palette.edge;
        plate(g,b.reduced(1),colour,rim,b.getHeight()*.16f,1.3f);
        label(g,b.reduced(4,0),getButtonText(),b.getHeight()*.45f,on?palette.dark:palette.ink);
    }
    void available(bool yes){setEnabled(yes);setAlpha(yes?1.f:.44f);}
};
class Control final:public juce::Slider {
    void drawStrip(Graphics& g,Box b){
        const auto x=b.getWidth(),h=b.getHeight();
        const auto caption=b.withHeight(.57f*h).reduced(3,0);
        label(g,caption.withWidth(.54f*x),getTitle(),h*.37f,ink,Justify::centredLeft);
        label(g,caption.withTrimmedLeft(.52f*x),getTextFromValue(getValue()),.37f*h,
              signal,Justify::centredRight);
        const float y=.775f*h,a=h*.145f,bx=x-a;
        const float at=a+float(valueToProportionOfLength(getValue()))*(bx-a);
        const auto p=juce::Line<float>({a,y},{bx,y});
        g.setColour(edge);g.drawLine(p,h*.09f);
        g.setColour(signal);
        g.drawLine(bipolar?x*.5f:a,y,at,y,h*.09f);
        if(bipolar)g.drawLine(x*.5f,y-h*.09f,x*.5f,y+h*.09f,1.5f);
        g.fillEllipse(centre({at,y},h*.25f,h*.25f));
    }
    void drawDial(Graphics& g,Box b){
        auto h=b.getHeight();
        const auto diameter=std::min(h*.58f,b.getWidth()*.75f);
        const auto radius=diameter*.5f;
        const auto p=b.getCentre();
        const float from=-2.38f,to=2.38f;
        const float value=from+(to-from)*float(valueToProportionOfLength(getValue()));
        const auto pen=std::max(2.f,.116f*radius);
        constexpr auto pi=juce::MathConstants<float>::pi;
        auto arc=[&](Colour c,float start,float end){
            Path path;
            path.addCentredArc(p.x,p.y,radius,radius,0,start,end,true);
            g.setColour(c);stroke(g,path,pen);
        };
        arc(edge,from,to);
        const auto start=bipolar?0.f:from;
        arc(signal,std::min(start,value),std::max(start,value));
        auto face=centre(p,diameter,diameter).reduced(pen*1.65f);
        g.setColour(shadow);
        g.fillEllipse(face.translated(0,pen*.85f));
        g.setGradientFill(juce::ColourGradient(edge.brighter(.19f),p.x,face.getY(),
                                              shadow,p.x,face.getBottom(),false));
        g.fillEllipse(face);
        g.setColour(ink.withAlpha(.25f));g.drawEllipse(face,1);
        g.setColour(signal);
        const auto angle=value-pi*.5f;
        const auto marker=Point(std::cos(angle),std::sin(angle))*radius;
        g.drawLine(juce::Line<float>(p+marker*.23f,p+marker*.74f),pen);
        const auto font=std::min({28.f,b.getWidth()*.153f,h*.157f});
        label(g,b.withHeight(h*.18f),getTitle(),font,ink);
        label(g,b.withTrimmedTop(h*.79f),getTextFromValue(getValue()),font,signal);
    }
public:
    Colour ink,edge,signal,shadow;
    bool bipolar=false;
    Control(){
        setTextBoxStyle(NoTextBox,false,0,0);
        setSliderStyle(RotaryHorizontalVerticalDrag);
        setMouseDragSensitivity(190);
        setWantsKeyboardFocus(true);
    }
    void tint(const Palette& c,int lane){
        ink=c.ink;signal=c.signal[lane];edge=c.edge;shadow=c.dark;
    }
    void paint(Graphics& g)override{
        auto b=getLocalBounds().toFloat();
        if(hasKeyboardFocus(false)||isMouseOverOrDragging()){
            g.setColour(signal.withAlpha(.07f));
            g.fillRoundedRectangle(b,7);
            if(hasKeyboardFocus(false)){
                g.setColour(signal.withAlpha(.5f));g.drawRoundedRectangle(b.reduced(1),7,1);
            }
        }
        if(getSliderStyle()==LinearHorizontal)drawStrip(g,b);
        else drawDial(g,b);
    }
};
inline void glyph(Graphics& g,Point p,int id,Colour ink){
    Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::translation(p.x-16,p.y-12));
    g.setColour(ink);
    Path line;
    auto seg=[&](float x,float y,float a,float b){line.startNewSubPath(x,y);line.lineTo(a,b);};
    switch(id){
        case 0:
            for(int i=0;i<7;i++){
                static constexpr float amplitude[]={3,6,2,9,12,6,3};
                seg(1+5*i,12-amplitude[i],1+5*i,12+amplitude[i]);
            }
            break;
        case 1:
            seg(8,21,8,2);seg(2,8,8,2);line.lineTo(14,8);
            seg(24,2,24,21);seg(18,15,24,21);line.lineTo(30,15);break;
        case 2:
            for(int k=0;k<2;k++){
                line.startNewSubPath(1,6+12*k);
                for(int i=1;i<=29;i++)line.lineTo(i+1,6+12*k-5*std::sin(i*(k?.21666f:.43332f)));
            }
            break;
        case 3:
            for(float y:{5.f,12.f,19.f}){
                line.startNewSubPath(1,y);line.cubicTo(11,y-11,19,y+11,31,y);
            }
            break;
        case 4:
            line.startNewSubPath(1,16);
            for(int i=0;i<3;i++){line.lineTo(i*9+8,3);line.lineTo(i*9+6,21);}
            line.lineTo(31,8);break;
        case 5:
            seg(1,20,7,20);line.cubicTo(14,20,14,4,24,4);line.lineTo(31,4);
            seg(1,11,8,11);seg(24,13,31,13);break;
        case 6:
            line.addRoundedRectangle(1,5,30,18,3);
            line.addRoundedRectangle(10,1,12,4,1);
            seg(1,14,31,14);
            for(int i=0;i<4;i++)g.fillEllipse(4+i*7,17,3,3);
            break;
        case 7:
            line.addRoundedRectangle(5,1,22,22,2);
            for(int i=0;i<4;i++)line.addEllipse(8+(i%2)*9,4+(i/2)*9,7,7);
            break;
        case 8:
            for(int i=0;i<4;i++){
                float x=4+i*8,y=5+(i*7)%14;
                seg(x,2,x,y-3);seg(x,y+3,x,22);seg(x-3,y,x+3,y);
            }
            break;
        case 9:
            for(int i=0;i<3;i++){
                line.startNewSubPath(1,12);line.cubicTo(10,2-i*4,25,20+i*4,31,12);
            }
            break;
        case 10:
            for(int i=0;i<5;i++){
                g.setColour(ink.withMultipliedAlpha(1-.15f*i));
                g.fillRoundedRectangle(2+i*6,1+i*2,4,22-i*4,2);
            }
            break;
        case 11:
            g.fillEllipse(1,10,4,4);
            for(int i=0;i<4;i++){
                float x=7+i*6,r=4+2.35f*i;
                line.startNewSubPath(x,12-r);
                line.quadraticTo(x+r*.75f,12,x,12+r);
            }
            break;
    }
    g.setColour(ink);stroke(g,line,2);
}
}
