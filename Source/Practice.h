#pragma once
#include "UiLanguage.h"
namespace rift {
class PracticeBar final : public Component {
    Processor& p;
    TextButton transport,metronome;
    ComboBox pattern;
    Slider tempo,volume;
    SliderParameterAttachment tempoLink,volumeLink;
    ButtonParameterAttachment playLink;
    static constexpr int click=numGrooves-1,songId=numGrooves+1;
    int lit=-1,lastBeat=0,songBeat=-1,hostTempo=0,displayId=0;
    bool follow=false;
    Colour text,orange;
    void tag(Graphics& g,String s,int x,int w){
        g.setColour(text);g.setFont(FontOptions(getWidth()<640?12.f:13.f,Font::bold).withKerningFactor(.04f));
        g.drawFittedText(s,x,0,w,getHeight(),Justification::centred,1);
    }
    void style(Slider& s,const Theme& theme){
        s.setColour(Slider::textBoxTextColourId,text);
        s.setColour(Slider::textBoxBackgroundColourId,theme.tint(0xff100f0e));
        s.setColour(Slider::textBoxOutlineColourId,theme.tint(0xff554b40));
        s.setColour(Slider::trackColourId,orange);
        s.setColour(Slider::thumbColourId,text);
        s.setColour(Slider::backgroundColourId,theme.tint(0xff4a413b));
    }
    void choose(int id){
        if(!isPositiveAndBelow(id-1,songId))return;
        auto song=p.drums.song();
        const int beat=p.beat->getIndex();
        if(id==click+1&&(song.enabled||beat!=click)){
            songBeat=song.enabled?beat:-1;
            if(beat!=click)lastBeat=beat;
        }
        if(song.enabled!=(id==songId)){
            song.enabled=id==songId;
            if(p.drums.changeSong(song))p.dirty();
        }
        const int next=id==songId?songBeat:id-1;
        if(next>=0&&beat!=next){
            p.beat->beginChangeGesture();*p.beat=next;p.beat->endChangeGesture();
        }
        animate();
    }
    void updateTransport(){
        const bool on=transport.getToggleState();
        transport.setButtonText(follow?(on?uiText("Disarm","Снять"):uiText("Arm","Готов")):
                                        (on?uiText("STOP","СТОП"):uiText("PLAY","ПУСК")));
    }
public:
    explicit PracticeBar(Processor& proc):p(proc),
        tempoLink(*p.bpm,tempo),volumeLink(*p.kitVolume,volume),playLink(*p.drumPlay,transport){
        setOpaque(true);
        transport.setClickingTogglesState(true);
        transport.setComponentID("rhythmPlay");metronome.setComponentID("rhythmClick");
        pattern.setComponentID("rhythmPattern");tempo.setComponentID("rhythmTempo");
        transport.onStateChange=[this]{updateTransport();};
        for(int i=0;i<numGrooves;++i)pattern.addItem(grooves[i].name,i+1);
        pattern.addSeparator();pattern.addItem("Song",songId);
        pattern.onChange=[this]{choose(pattern.getSelectedId());};
        metronome.onClick=[this]{
            const bool active=p.beat->getIndex()==click&&!p.drums.song().enabled;
            choose(!active?click+1:songBeat>=0?songId:lastBeat+1);
        };
        pattern.setJustificationType(Justification::centred);
        addAndMakeVisible(transport);addAndMakeVisible(pattern);addAndMakeVisible(metronome);
        tempo.setSliderStyle(Slider::IncDecButtons);
        tempo.setIncDecButtonsMode(Slider::incDecButtonsDraggable_AutoDirection);
        tempo.setTextBoxStyle(Slider::TextBoxLeft,false,51,30);
        tempo.setDoubleClickReturnValue(true,120);
        volume.setSliderStyle(Slider::LinearHorizontal);
        volume.setTextBoxStyle(Slider::TextBoxRight,false,50,30);
        volume.setTextValueSuffix(" %");volume.setDoubleClickReturnValue(true,38);
        addAndMakeVisible(tempo);addAndMakeVisible(volume);
        translate();animate();
    }
    void applyTheme(const Theme& theme){
        text=theme.text;orange=theme.accent;
        for(auto* b:{&transport,&metronome}){
            b->setColour(TextButton::buttonColourId,theme.tint(0xff342a21));
            b->setColour(TextButton::buttonOnColourId,orange);
            b->setColour(TextButton::textColourOffId,b==&transport?orange:text);
            b->setColour(TextButton::textColourOnId,Colours::black);
            b->setColour(ComboBox::outlineColourId,theme.tint(0xff544b42));
        }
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
    void translate(){
        tempo.setTitle(uiText("Tempo in BPM","Темп в BPM"));pattern.setTitle(uiText("Drum pattern or song","Ритм или песня"));
        volume.setTitle(uiText("Drum level","Громкость барабанов"));
        metronome.setButtonText(uiText("Metronome","Метроном"));
        metronome.setTooltip(uiText("Switch to the click. Press again to return to the last rhythm.","Включи метроном. Повторное нажатие вернёт ритм."));
        pattern.changeItemText(songId,uiText("Song","Песня"));
        if(displayId==songId)pattern.setSelectedId(songId,dontSendNotification);
        updateTransport();repaint();
    }
    void resized()override{
        const int w=getWidth(),h=jlimit(30,42,getHeight()/2+4),y=(getHeight()-h)/2;
        const bool small=w<670;
        const int gap=small?5:9,tag=small?36:42;
        transport.setBounds(gap,y,jlimit(58,92,w/10),h);
        pattern.setBounds(transport.getRight()+gap,y,jlimit(115,230,w/5),h);
        metronome.setBounds(pattern.getRight()+gap,y,jlimit(90,132,w/7),h);
        tempo.setBounds(metronome.getRight()+tag,y,jlimit(98,136,w/7),h);
        const int x=tempo.getRight()+tag;
        volume.setBounds(x,y,jmax(0,w-x-(small?40:54)),h);
        volume.setTextBoxStyle(small?Slider::NoTextBox:Slider::TextBoxRight,false,50,30);
    }
    bool clockRunning()const{return p.drumPlay->get()&&p.read(power)>.5f&&!p.drums.songFinished();}
    void animate(){
        const auto song=p.drums.song();
        const int beat=p.beat->getIndex(),id=song.enabled?songId:beat+1;
        if(beat!=click)lastBeat=beat;
        if(id!=click+1)songBeat=-1;
        if(displayId!=id){displayId=id;pattern.setSelectedId(id,dontSendNotification);}
        metronome.setToggleState(id==click+1,dontSendNotification);
        const int t=song.follow?p.drums.hostTempo():0;
        if(follow!=song.follow||hostTempo!=t){
            follow=song.follow;hostTempo=t;tempo.setVisible(!follow);
            updateTransport();repaint();
        }
        int now=p.drumStep.load(std::memory_order_relaxed);
        if(now!=lit){lit=now;repaint(getWidth()-80,0,80,getHeight());}
    }
    void paint(Graphics& g)override{
        const auto& theme=p.palette();
        g.setGradientFill(ColourGradient(theme.tint(0xff292521),0,0,theme.tint(0xff100f0e),0,float(getHeight()),false));
        g.fillAll();g.setColour(theme.tint(0xff51443a));g.drawHorizontalLine(0,0,float(getWidth()));
        const bool small=getWidth()<670;
        tag(g,follow?"DAW":"BPM",metronome.getRight(),tempo.getX()-metronome.getRight());
        if(follow)tag(g,hostTempo>0?String(hostTempo*.001,2)+" BPM":uiText("No clock","Нет темпа"),tempo.getX(),tempo.getWidth());
        tag(g,"VOL",tempo.getRight(),volume.getX()-tempo.getRight());
        const int step=small?9:12;
        for(int i=0;i<4;i++){
            g.setColour(lit>=0&&i==lit/4%4?orange:theme.tint(0xff564A40));
            g.fillRoundedRectangle(float(getWidth()-step*(4-i)),getHeight()*.5f-4,float(step-4),8,2);
        }
    }
};
}
