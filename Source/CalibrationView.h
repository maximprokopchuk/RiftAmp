#pragma once
namespace rift {
// A/B monitoring is temporary. Only Apply and Reset write a host parameter.
class CalibrationView final : public Component,private Timer {
    Processor& proc;
    const std::atomic<bool>* monitor;
    TextButton close{"Close"},action{"Start 10 s"},secondary{"Reset"},retry{"Retry"};
    uint32_t token=0;
    bool audition=false;
    InputCalibration::Report report;
    Colour accent{0xffffa448};
    const Colour cream{0xfffaebd9},muted{0xffc6b6a7};
    using Scan=InputCalibration;
    bool mutedInput() const{return monitor&&!monitor->load();}
    static String level(float db){
        if(std::abs(db)<.05f)db=0;
        return String(db>0?"+":"")+String(db,1)+" dB";
    }
    void discard(){
        proc.calibration.preview(token,false);
        proc.calibration.cancel();
        audition=false;token=0;report={};
    }
    void begin(){
        if(mutedInput())return;
        discard();token=proc.calibration.start();refresh();
    }
    void timerCallback()override{refresh();}
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(494,312);}
public:
    explicit CalibrationView(Processor& p,const std::atomic<bool>* m):proc(p),monitor(m){
        setComponentID("calibration");
        setWantsKeyboardFocus(true);
        for(auto* b:{&close,&action,&secondary,&retry}){
            b->setColour(TextButton::buttonColourId,Colour(0xff352e29));
            b->setColour(TextButton::textColourOffId,cream);
            addAndMakeVisible(b);
        }
        close.setComponentID("close");action.setComponentID("primary");
        secondary.setComponentID("compare");retry.setComponentID("retry");
        action.setColour(TextButton::buttonColourId,accent);
        action.setColour(TextButton::textColourOffId,Colour(0xff17120e));
        close.onClick=[this]{dismiss();};
        retry.onClick=[this]{begin();};
        action.onClick=[this]{
            refresh();
            if(!token)begin();
            else if(report.progress==Scan::ready){
                proc.applyTrim(.1f*report.trimTenths);
                dismiss();
            }else if(report.progress>Scan::ready)begin();
            else{discard();refresh();}
        };
        secondary.onClick=[this]{
            refresh();
            if(!token)proc.applyTrim(0);
            else if(report.progress==Scan::ready){
                audition=!audition;
                proc.calibration.preview(token,audition);
            }
            refresh();
        };
    }
    ~CalibrationView() override{stopTimer();discard();}
    void applyTheme(const Theme& t){
        accent=t.accent;
        action.setColour(TextButton::buttonColourId,accent);repaint();
    }
    void open(){
        discard();setVisible(true);toFront(false);refresh();startTimerHz(15);
        if(isShowing())grabKeyboardFocus();
    }
    void dismiss(){
        stopTimer();discard();setVisible(false);
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        dismiss();return true;
    }
    void refresh(){
        if(token&&(!proc.calibration.current(token)||mutedInput()))discard();
        report=proc.calibration.read(token);
        bool ready=report.progress==Scan::ready;
        action.setButtonText(!token?"Start 10 s":ready?"Apply":report.progress>Scan::ready?"Retry":"Cancel");
        action.setEnabled(!mutedInput());
        secondary.setVisible(!token||ready);
        secondary.setButtonText(!token?"Reset":audition?"Hear current":"Preview");
        secondary.setEnabled(ready||std::abs(proc.inputTrim->get())>.05f);
        retry.setVisible(ready);
        repaint();
    }
    void resized() override{
        auto b=card();
        close.setBounds(b.getRight()-97,b.getY()+21,71,29);
        retry.setBounds(b.getX()+26,b.getBottom()-62,88,36);
        secondary.setBounds(b.getRight()-283,b.getBottom()-62,122,36);
        action.setBounds(b.getRight()-151,b.getBottom()-62,125,36);
    }
    void paint(Graphics& g)override{
        const auto b=card();
        const int x=b.getX()+26,y=b.getY(),w=b.getWidth()-52;
        g.fillAll(Colour(0xbd080707));
        g.setGradientFill(ColourGradient(Colour(0xff2a2521),0,float(y),Colour(0xff161413),0,float(y+312),false));
        g.fillRoundedRectangle(b.toFloat(),14);
        g.setColour(Colour(0xff766151));g.drawRoundedRectangle(b.toFloat(),14,1);
        auto line=[&](String text,int top,int height,int size,Colour colour,bool bold=false,int width=442){
            g.setFont(FontOptions(float(size),bold?Font::bold:Font::plain));g.setColour(colour);
            g.drawFittedText(text,x,y+top,width,height,Justification::centredLeft,2,.95f);
        };
        line("INPUT CALIBRATION",20,32,19,accent,true,340);
        const auto step=report.progress;
        const bool ready=step==Scan::ready;
        String title,hint;
        if(!token){
            title="Play for 10 seconds";
            hint=mutedInput()?"Close this panel and enable Monitor to hear your guitar.":
                "Start, then play your usual riffs and a few strong chords. You can also play a recorded DI through RIFT.";
        }else if(ready){
            title="Suggested trim   "+level(.1f*report.trimTenths);
            hint=audition?"Hearing the proposed level. Compare it with the current setting or apply it to keep the change.":
                "Check your listening volume, then preview the new level. Close to keep your current setting.";
        }else if(step==Scan::clipping){
            title="Input near clipping";hint="Lower the gain on your audio interface or the DI level in your DAW, then retry.";
        }else if(step==Scan::invalid){
            title="Invalid input";hint="Check your audio device and signal chain, then retry.";
        }else if(step==Scan::insufficient){
            title="Not enough signal";hint="Check the guitar input and monitoring. Play a few clear chords or start DI playback, then retry.";
        }else{
            title="Listening    "+String((100-step)*.1,1)+" s left";
            hint=!report.token?"Waiting for audio. Start playback or enable input monitoring on your track.":"Play a mix of palm mutes, open chords and quieter notes. Keep the interface gain steady.";
        }
        line(title,65,41,26,cream,true);line(hint,111,46,16,muted);
        const float fraction=ready?1.f:step<=100?step*.01f:0.f;
        g.setColour(Colour(0xff463d36));g.fillRoundedRectangle(float(x),float(y+173),float(w),7,3.f);
        if(fraction>0){g.setColour(accent);g.fillRoundedRectangle(float(x),float(y+173),w*fraction,7,3.f);}
        line("Current   "+level(proc.inputTrim->get()),190,34,15,cream,true,203);
        String db=report.peakTenths<=-960?String("--"):String(.1*report.peakTenths,1);
        g.setColour(muted);g.setFont(FontOptions(15));
        g.drawText("Input peak   "+db+" dBFS",x+207,y+190,w-207,34,Justification::centredRight);
    }
};
}
