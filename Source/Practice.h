#pragma once
#include "UiLanguage.h"
namespace rift {
class PracticeBar final : public Component {
    Processor& p;
    TextButton transport;
    ComboBox pattern;
    Slider tempo,volume;
    ComboBoxParameterAttachment beatLink;
    SliderParameterAttachment tempoLink,volumeLink;
    ButtonParameterAttachment playLink;
    int lit=-1;
    Colour text,orange;
    void tag(Graphics& g,String s,int x,int w){
        g.setColour(text);g.setFont(FontOptions(13,Font::bold).withKerningFactor(.06f));
        g.drawText(s,x,0,w,getHeight(),Justification::centred);
    }
    void style(Slider& s,const Theme& theme){
        s.setColour(Slider::textBoxTextColourId,text);
        s.setColour(Slider::textBoxBackgroundColourId,theme.tint(0xff100f0e));
        s.setColour(Slider::textBoxOutlineColourId,theme.tint(0xff554b40));
        s.setColour(Slider::trackColourId,orange);
        s.setColour(Slider::thumbColourId,text);
        s.setColour(Slider::backgroundColourId,theme.tint(0xff4a413b));
    }
    ComboBox& populate(){
        for(int i=0;i<numGrooves;++i)pattern.addItem(grooves[i].name,i+1);
        return pattern;
    }
public:
    explicit PracticeBar(Processor& proc):p(proc),beatLink(*p.beat,populate()),
        tempoLink(*p.bpm,tempo),volumeLink(*p.kitVolume,volume),playLink(*p.drumPlay,transport){
        setOpaque(true);
        transport.setClickingTogglesState(true);
        transport.onStateChange=[this]{transport.setButtonText(transport.getToggleState()?uiText("STOP","СТОП"):uiText("PLAY","ПУСК"));};
        transport.onStateChange();
        pattern.setJustificationType(Justification::centred);
        addAndMakeVisible(transport);addAndMakeVisible(pattern);
        tempo.setSliderStyle(Slider::IncDecButtons);
        tempo.setIncDecButtonsMode(Slider::incDecButtonsDraggable_AutoDirection);
        tempo.setTextBoxStyle(Slider::TextBoxLeft,false,51,30);
        tempo.setDoubleClickReturnValue(true,120);
        volume.setSliderStyle(Slider::LinearHorizontal);
        volume.setTextBoxStyle(Slider::TextBoxRight,false,50,30);
        volume.setTextValueSuffix(" %");volume.setDoubleClickReturnValue(true,38);
        addAndMakeVisible(tempo);addAndMakeVisible(volume);
        tempo.setTitle("Tempo in BPM");pattern.setTitle("Beat");volume.setTitle("Drum level");
    }
    void applyTheme(const Theme& theme){
        text=theme.text;orange=theme.accent;
        transport.setColour(TextButton::buttonColourId,theme.tint(0xff342a21));
        transport.setColour(TextButton::buttonOnColourId,orange);
        transport.setColour(TextButton::textColourOffId,orange);
        transport.setColour(TextButton::textColourOnId,Colours::black);
        pattern.setColour(ComboBox::backgroundColourId,theme.tint(0xff100f0e));
        pattern.setColour(ComboBox::textColourId,text);
        pattern.setColour(ComboBox::arrowColourId,orange);
        pattern.setColour(ComboBox::outlineColourId,theme.tint(0xff544b42));
        style(tempo,theme);style(volume,theme);
        for(auto* child:tempo.getChildren())if(auto* button=dynamic_cast<TextButton*>(child)){
            button->setColour(TextButton::buttonColourId,theme.tint(0xff342a21));
            button->setColour(TextButton::textColourOffId,text);
        }
        repaint();
    }
    void translate(){transport.onStateChange();repaint();}
    void resized()override{
        const int w=getWidth(),y=(getHeight()-32)/2;
        const int a=w<630?58:73,pw=w<630?130:w/4;
        transport.setBounds(4,y,a,32);
        pattern.setBounds(a+12,y,pw,32);
        tempo.setBounds(pattern.getRight()+42,y,106,32);
        volume.setBounds(tempo.getRight()+39,y,jmax(0,w-(tempo.getRight()+39)-52),32);
        volume.setTextBoxStyle(w<630?Slider::NoTextBox:Slider::TextBoxRight,false,50,30);
    }
    void animate(){
        int now=p.drumStep.load(std::memory_order_relaxed);
        if(now!=lit){lit=now;repaint(getWidth()-80,0,80,getHeight());}
    }
    void paint(Graphics& g)override{
        const auto& theme=p.palette();
        g.setGradientFill(ColourGradient(theme.tint(0xff292521),0,0,theme.tint(0xff100f0e),0,float(getHeight()),false));
        g.fillAll();g.setColour(theme.tint(0xff51443a));g.drawHorizontalLine(0,0,float(getWidth()));
        tag(g,"BPM",pattern.getRight(),42);tag(g,"VOL",tempo.getRight(),39);
        for(int i=0;i<4;i++){
            g.setColour(lit>=0&&i==lit/4%4?orange:theme.tint(0xff564A40));
            g.fillRoundedRectangle(float(getWidth()-46+12*i),getHeight()*.5f-4,7,8,2);
        }
    }
};
}
