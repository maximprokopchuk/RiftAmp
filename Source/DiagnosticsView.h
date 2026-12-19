#pragma once
#include "Diagnostics.h"
#include "Theme.h"

namespace rift {
class DiagnosticsView final : public juce::Component,private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Ink=juce::Colour;
    using Text=juce::String;
    using Align=juce::Justification;
    static constexpr float width=858,height=554;
    Processor& proc;
    Diagnostics::Report report;
    juce::TextButton close{"Close"},reset{"Reset stats"};
    Ink accent,text,sub,line,bg,card,bed;
    const Ink danger{0xffff8067},ok{0xff9fdfb1};
    std::array<float,120> history{};
    int stored=0,idle=0;
    float scale()const noexcept{
        return juce::jmax(.01f,juce::jmin((getWidth()-22.f)/width,(getHeight()-18.f)/height,1.35f));
    }
    juce::Point<float> origin()const noexcept{
        return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};
    }
    void timerCallback()override{refresh();}
    void visibilityChanged()override{
        if(isVisible())startTimerHz(10);
        else stopTimer();
    }
public:
    explicit DiagnosticsView(Processor& p):proc(p){
        setComponentID("diagnostics");setTitle("Audio diagnostics");
        setWantsKeyboardFocus(true);
        for(auto* b:{&close,&reset}){
            b->setComponentID(b->getButtonText());
            b->setMouseCursor(juce::MouseCursor::PointingHandCursor);
            addAndMakeVisible(b);
        }
        close.onClick=[this]{setVisible(false);};
        reset.onClick=[this]{proc.diagnostics.reset();stored=0;repaint();};
        applyTheme(proc.palette());
    }
    ~DiagnosticsView()override{stopTimer();}
    void applyTheme(const Theme& theme){
        accent=theme.accent;text=theme.text;sub=theme.tint(0xffc7baad);
        line=theme.tint(0xff594b41);bg=theme.tint(0xff1a1715);
        card=theme.tint(0xff28221e);bed=theme.tint(0xff100f0e);
        close.setColour(juce::TextButton::buttonColourId,accent);
        close.setColour(juce::TextButton::textColourOffId,bed);
        reset.setColour(juce::TextButton::buttonColourId,card);
        reset.setColour(juce::TextButton::textColourOffId,text);
        repaint();
    }
    void open(){
        setVisible(true);toFront(false);refresh();
        if(isShowing())grabKeyboardFocus();
    }
    void refresh(){
        Diagnostics::Report now;
        if(!proc.diagnostics.read(now))return;
        if(now.rate!=report.rate||now.blocks<report.blocks||now.offline!=report.offline)stored=0;
        if(!now.blocks||now.blocks==report.blocks)idle=std::min(12,idle+1);
        else{
            idle=0;
            if(stored==int(history.size()))std::move(history.begin()+1,history.end(),history.begin());
            else ++stored;
            history[stored-1]=float(now.average);
        }
        report=now;
        if(idle<12)repaint();
    }
    void resized()override{
        close.setBounds((Box(744,20,90,35)*scale()+origin()).toNearestInt());
        reset.setBounds((Box(610,20,122,35)*scale()+origin()).toNearestInt());
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k!=juce::KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void mouseDown(const juce::MouseEvent& e)override{
        if(!(Box(0,0,width,height)*scale()+origin()).contains(e.position))setVisible(false);
    }
    void paint(juce::Graphics& g)override{
        const auto& d=report;
        const bool measured=d.blocks>0,live=measured&&idle<10;
        auto format=[](double n,int precision=1){return Text(n,precision);};
        auto label=[&](Box b,Text value,float size,Ink colour,bool bold=false,int alignment=Align::centredLeft){
            g.setColour(colour);
            g.setFont(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
            g.drawFittedText(value,b.toNearestInt(),juce::Justification(alignment),1,.8f);
        };
        auto panel=[&](Box b){
            g.setGradientFill(juce::ColourGradient(card.brighter(.045f),0,b.getY(),card,0,b.getBottom(),false));
            g.fillRoundedRectangle(b,10);
            g.setColour(line.withAlpha(.72f));g.drawRoundedRectangle(b,10,1);
        };
        g.fillAll(Ink(0xca090808));
        auto o=origin();
        g.addTransform(juce::AffineTransform::scale(scale()).translated(o.x,o.y));
        g.setColour(bg);g.fillRoundedRectangle({0,0,width,height},16);
        g.setColour(line);g.drawRoundedRectangle({0,0,width,height},16,1.35f);
        label({26,0,320,74},"AUDIO DIAGNOSTICS",25,accent,true);
        const auto status=!measured?"Waiting for audio":!live?"Paused":d.offline?"Offline render":"Live audio";
        g.setColour(!live?sub:ok);g.fillEllipse(413,33,9,9);
        label({432,0,160,74},status,17,text,true);
        panel({24,75,810,195});
        label({44,90,310,25},"RIFT CPU   /   AVERAGE",16,sub,true);
        const auto loadColour=d.average>=100?danger:accent;
        label({42,114,290,75},measured?format(d.average)+"%":"--",64,loadColour,true);
        for(int i=0;i<32;++i){
            g.setColour(d.average*32>100*i?(i>=29?danger:accent):line);
            g.fillRoundedRectangle(45.f+i*8.6f,195,6.1f,21,1.5f);
        }
        label({44,224,266,30},measured?"Peak  "+format(d.peak)+"%":"Peak  --",17,d.peak>=100?danger:text,true);
        for(int i=0;i<3;++i){
            float y=102+i*65;
            g.setColour(line);g.drawHorizontalLine(int(y),395,810);
            label({331,y-12,54,24},Text(100-i*50)+"%",14,sub,false,Align::centredRight);
        }
        g.setColour(line.withAlpha(.55f));
        for(int i=0;i<=6;++i)g.drawVerticalLine(395+i*69,102,232);
        if(stored>0){
            juce::Path trace;
            float dx=414.f/(history.size()-1);
            const float first=809.f-(stored-1)*dx;
            auto last=0.f;
            for(int i=0;i<stored;++i){
                last=232.f-1.3f*std::clamp(history[i],0.f,100.f);
                if(!i)trace.startNewSubPath(first,last);
                else trace.lineTo(first+i*dx,last);
            }
            auto shade=trace;
            shade.lineTo(809,232);shade.lineTo(first,232);shade.closeSubPath();
            g.setGradientFill(juce::ColourGradient(loadColour.withAlpha(.36f),0,last-10,
                                                   loadColour.withAlpha(.02f),0,232,false));
            g.fillPath(shade);
            g.setColour(loadColour);g.strokePath(trace,juce::PathStrokeType(2.f));
            g.fillEllipse(805,last-4,8,8);
        }
        label({395,236,415,27},"Recent average",14,sub);
        label({395,236,415,27},"Latest",14,sub,false,Align::centredRight);

        panel({24,282,810,88});
        auto metric=[&](int i,Text key,Text value,Ink valueColour){
            float x=44+i*202.f;
            if(i){g.setColour(line);g.drawVerticalLine(int(x)-20,302,350);}
            label({x,292,172,26},key,15,sub,true);
            label({x,317,172,42},value,25,valueColour,true);
        };
        metric(0,"LAST BLOCK",measured?format(d.elapsed,3)+" ms":"--",text);
        metric(1,"TIME AVAILABLE",measured?format(d.budget(),3)+" ms":"--",text);
        metric(2,"OVER BUDGET",!measured||d.offline?"--":Text(juce::int64(d.over)),d.over?danger:text);
        metric(3,"SAMPLE RATE",d.rate>0?format(d.rate,0)+" Hz":"--",text);

        panel({24,382,810,105});
        auto delay=[&](float x,Text key,Text value,Text detail){
            label({x,392,244,24},key,15,sub,true);
            label({x,414,244,36},value,24,text,true);
            label({x,453,244,22},detail,15,sub);
        };
        delay(44,"BLOCK SIZE",measured?Text(d.frames)+" samples":"--",
              measured?Text(d.quality)+"x mode   /   "+Text(d.pedals)+" active pedals":"Current callback");
        delay(314,"REPORTED LATENCY",measured?format(d.ms(d.latency),2)+" ms":"--",
              measured?Text(d.latency)+" samples for compensation":"Reported to the host");
        const auto io=d.deviceMs();
        delay(584,"DEVICE I/O ESTIMATE",io>0?format(io,2)+" ms":"Unavailable",
              d.input<0?"Check your DAW settings":io>0?"Includes device buffers":"Check Audio Settings");

        Text tip;
        if(!measured)tip="Start audio playback to see processing time and host latency.";
        else if(d.offline)tip="Offline rendering has no live deadline. The chart compares processing time with block duration.";
        else if(d.average>75||d.over)tip="Try a larger buffer or lower Live quality. Over-budget blocks can cause clicks.";
        else if(proc.read(transpose)!=0)tip="Transpose uses delayed pitch voices. Their timing varies with the note and pitch shift.";
        else tip="100% uses the whole block. The host, other plug-ins and devices also need time.";
        label({36,495,786,48},tip,16,sub,false,Align::centred);
    }
};
}
