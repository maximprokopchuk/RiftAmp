#pragma once
#include "Tuner.h"

namespace rift {
class TunerButton final : public juce::Button {
public:
    TunerButton():Button("Chromatic tuner"){
        setComponentID("tune");setTitle("Open chromatic tuner");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void paintButton(juce::Graphics& g,bool hover,bool down)override{
        const auto bounds=getLocalBounds().toFloat().reduced(.75f);
        g.setColour(juce::Colour(down?0xff56361c:hover?0xff392a1e:0xff231e19));
        g.fillRoundedRectangle(bounds,5.f);
        g.setColour(juce::Colour(hover?0xffffa448:0xff72533a));
        g.drawRoundedRectangle(bounds,5.f,1.f);
        g.setColour(juce::Colour(0xffffb563));
        g.setFont(juce::FontOptions(getWidth()*.285f,juce::Font::bold));
        g.drawFittedText("TUNE",getLocalBounds(),juce::Justification::centred,1);
    }
};

// The meter reads the dry guitar, before input trim, gate, transposition and drums.
class TunerView final : public juce::Component,private juce::Timer {
    Tuner& tuner;
    juce::TextButton closeButton{"Close"};
    Tuner::Reading displayed{};
    uint32_t lastFrame=0;
    int misses=0;
    const juce::Colour ivory{0xfff9ead4},muted{0xffbaac9c},ember{0xffffa448},line{0xff4b4036};
    juce::Rectangle<int> card()const{
        const int w=juce::jlimit(538,760,juce::roundToInt(getWidth()*.62f));
        return getLocalBounds().withSizeKeepingCentre(w,juce::roundToInt(w*.56f));
    }
    void timerCallback()override{refresh();}
    void hide(){setVisible(false);}
public:
    explicit TunerView(Tuner& t):tuner(t){
        setComponentID("tuner");setTitle("Chromatic tuner");
        closeButton.setComponentID("closeTuner");
        closeButton.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff352c24));
        closeButton.setColour(juce::TextButton::textColourOffId,ivory);
        closeButton.onClick=[this]{hide();};
        addAndMakeVisible(closeButton);
    }
    ~TunerView()override{stopTimer();tuner.enable(false);}
    void show(){
        toFront(false);setVisible(true);
        if(isShowing())closeButton.grabKeyboardFocus();
    }
    void visibilityChanged()override{
        displayed={};lastFrame=0;misses=0;
        tuner.enable(isVisible());
        if(isVisible())startTimerHz(30);else stopTimer();
    }
    void refresh(){
        if(!isVisible())return;
        auto next=tuner.read();
        if(next.hz<=0.f||lastFrame==next.frame){
            if(++misses>=5 && displayed.hz>0.f){displayed={};repaint();}
            return;
        }
        lastFrame=next.frame;misses=0;
        if(displayed.midi==next.midi){
            next.cents=displayed.cents+.44f*(next.cents-displayed.cents);
            next.hz=displayed.hz+.44f*(next.hz-displayed.hz);
        }
        displayed=next;repaint();
    }
    void resized()override{
        auto b=card();
        closeButton.setBounds(b.getRight()-86,b.getY()+12,66,30);
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k!=juce::KeyPress::escapeKey)return false;
        hide();return true;
    }
    void mouseDown(const juce::MouseEvent& e)override{if(!card().contains(e.getPosition()))hide();}
    void paint(juce::Graphics& g)override{
        using namespace juce;
        const auto b=card().toFloat();
        g.fillAll(Colour(0xc00e0b08));
        g.setColour(Colour(0x73000000));g.fillRoundedRectangle(b.translated(0,7),16);
        g.setGradientFill(ColourGradient(Colour(0xff2e2822),b.getX(),b.getY(),Colour(0xff171514),b.getX(),b.getBottom(),false));
        g.fillRoundedRectangle(b,16);g.setColour(Colour(0xff75593f));g.drawRoundedRectangle(b,16,1.3f);
        g.setOrigin(int(b.getX()),int(b.getY()));
        const float w=b.getWidth(),h=b.getHeight(),mid=w/2;
        auto text=[&](const String& s,float x,float y,float width,float height,float size,Colour colour,int style=Font::plain,int align=Justification::centred){
            g.setColour(colour);g.setFont(FontOptions(size,style));
            g.drawText(s,Rectangle<float>(x,y,width,height),Justification(align),false);
        };
        text("CHROMATIC TUNER",24,0,240,54,17,ember,Font::bold,Justification::centredLeft);
        text("A4 = 440 Hz",w-230,0,128,54,15,muted,Font::plain,Justification::centredRight);
        g.setColour(line);g.fillRect(22.f,54.f,w-44.f,1.f);
        const bool locked=displayed.hz>0, centred=locked && std::abs(displayed.cents)<=3.f;
        const Colour accent=centred?Colour(0xffa0da83):ember;
        const float centreY=h*.352f;
        const auto note=locked?String(displayed.name())+String(displayed.octave()):String("--");
        text(note,mid-w*.155f,centreY-h*.157f,w*.31f,h*.314f,h*.238f,locked?ivory:line,Font::bold);
        auto centsText=locked?(displayed.cents>=.05f?String("+"):String())+
            String(std::abs(displayed.cents)<.05f?0.f:displayed.cents,1):String("--");
        text(centsText,20,centreY-30,w*.29f,36,28,locked?accent:muted,Font::bold);
        text("CENTS",20,centreY+7,w*.29f,22,13,muted,Font::bold);
        text(locked?String(displayed.hz,1):String("--"),w*.71f-20,centreY-30,w*.29f,36,28,locked?ivory:muted,Font::bold);
        text("Hz",w*.71f-20,centreY+7,w*.29f,22,14,muted,Font::bold);

        const float top=h*.541f,span=w-110,cy=top+h*.081f;
        g.setColour(Colour(0xff100f0e));g.fillRoundedRectangle(23,top,w-46,h*.235f,10);
        g.setColour(line);g.drawRoundedRectangle(23,top,w-46,h*.235f,10,1);
        g.setColour(Colour(0xff263321));g.fillRoundedRectangle(mid-span*.03f,cy-16,span*.06f,32,5);
        for(int i=-50;i<=50;i+=2){
            const auto x=mid+span*i*.01f;
            float tall=i%10==0?12.f:6.f;
            g.setColour(i==0?Colour(0xffa0da83):i%10==0?muted:Colour(0xff66584b));
            g.fillRect(x-1,cy-tall,2.f,tall*2);
            if(i%10==0)text((i>0?String("+"):String())+String(i),x-20,cy+14,40,22,13,i==0?ivory:muted);
        }
        if(locked){
            const auto x=mid+displayed.cents*.01f*span;
            g.setGradientFill(ColourGradient(accent.withAlpha(.48f),x,cy,accent.withAlpha(0.f),x+20,cy,true));
            g.fillRect(x-21,cy-20,42.f,40.f);
            g.setColour(accent);g.fillRoundedRectangle(x-2,cy-17,4,34,2);
            Path arrow;arrow.addTriangle(x-6,cy-24,x+6,cy-24,x,cy-17);g.fillPath(arrow);
        }
        const String guide=!locked?"Play one string":centred?"In tune":displayed.cents<0?"Tune up":"Tune down";
        text(guide,24,h*.786f,w-48,h*.112f,21,locked?accent:ivory,Font::bold);
        text(locked?"Dry guitar input":"Enable input monitoring to tune a live guitar",18,h*.89f,w-36,h*.075f,14,muted);
    }
};
}
