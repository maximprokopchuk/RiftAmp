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
        g.setColour(edge);g.drawLine(a,y,bx,y,h*.09f);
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
        const auto font=std::min({22.f,b.getWidth()*.147f,h*.197f});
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
}
