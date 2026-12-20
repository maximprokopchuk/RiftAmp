#pragma once
#include "UiLanguage.h"
namespace rift {
class LeadResponse final: public Component {
    Processor& proc;
    static constexpr int first=power+1,rows=rift::count-first;
    std::array<Slider,rows> controls;
    std::array<std::unique_ptr<SliderParameterAttachment>,rows> links;
    TextButton close{"Done"},reset{"Reset"},lead{"Use Lead"};
    enum class Mode { bypassed,nam,otherChannel,strike,modern,classic };
    Mode mode=Mode::otherChannel;
    Mode responseMode()const{
        if(!proc.enabledBlock(Route::Amplifier))return Mode::bypassed;
        // A loaded model replaces the native preamp. Reading the status avoids
        // copying the model and cabinet files on every editor timer tick.
        if(proc.rig.status().modelRate>0)return Mode::nam;
        if(proc.read(channel)!=2)return Mode::otherChannel;
        if(proc.ampModel->getIndex()==int(Head::Razor)&&proc.razorStrike->get())return Mode::strike;
        return proc.modernLead->get()?Mode::modern:Mode::classic;
    }
    String description()const{
        switch(mode){
            case Mode::bypassed:return uiText("Turn on the amp on path A to use Lead.","Включи усилитель в пути A для работы с Lead.");
            case Mode::nam:return uiText("NAM is active. Select a built-in amp to use Lead.","Активна NAM. Для Lead выбери встроенный усилитель.");
            case Mode::otherChannel:return uiText("Select Lead to hear these controls.","Выбери канал Lead, чтобы услышать изменения.");
            case Mode::strike:return uiText("Razor Lead · Strike adds attack and tightens the low end.","Razor Lead · Strike усиливает атаку и укорачивает бас.");
            case Mode::modern:return uiText("Modern · Tight controls the bass tail. Impact adds attack.","Modern · Tight укорачивает бас. Impact усиливает атаку.");
            case Mode::classic:return uiText("Classic · Original response at 5 / 5 / 5 / 0.","Classic · Исходный отклик 5 / 5 / 5 / 0.");
        }
        return {};
    }
    Colour accent{0xffffa448};
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(508,174+rows*74);}
    const char* hints[rows]={"Reduce low end before distortion for tighter palm mutes.",
        "Lift quiet notes for tapping and legato without changing the gate.",
        "Reduce string rub. Set to 0 to turn suppression off.",
        "Accentuate pick attacks and control bass between hits."};
    void setValue(int index,float value){
        auto* p=proc.pars[index];
        p->beginChangeGesture();proc.write(index,value,true);p->endChangeGesture();
    }
public:
    explicit LeadResponse(Processor& p):proc(p){
        setComponentID("response");
        setWantsKeyboardFocus(true);
        for(int i=0;i<rows;i++){
            auto& c=controls[i];auto& s=spec[first+i];
            c.setTitle(s.name);c.setComponentID(s.key);
            c.setSliderStyle(Slider::LinearHorizontal);
            c.setTextBoxStyle(Slider::TextBoxRight,false,60,30);
            c.setColour(Slider::textBoxTextColourId,Colour(0xfff9ead4));
            c.setColour(Slider::textBoxBackgroundColourId,Colour(0xff100f0e));
            c.setColour(Slider::textBoxOutlineColourId,Colour(0xff554b40));
            c.setColour(Slider::trackColourId,accent);
            c.setColour(Slider::thumbColourId,Colour(0xfff9ead4));
            c.setColour(Slider::backgroundColourId,Colour(0xff514740));
            addAndMakeVisible(c);
            links[i]=std::make_unique<SliderParameterAttachment>(*proc.pars[first+i],c);
            c.setDoubleClickReturnValue(true,s.def);
        }
        for(auto* b:{&close,&reset,&lead}){
            b->setColour(TextButton::buttonColourId,Colour(0xff352e29));
            b->setColour(TextButton::textColourOffId,Colour(0xfff9ead4));
            addAndMakeVisible(b);
        }
        close.setColour(TextButton::buttonColourId,accent);
        close.setColour(TextButton::textColourOffId,Colour(0xff17120e));
        close.onClick=[this]{setVisible(false);};
        reset.onClick=[this]{for(int i=first;i<rift::count;i++)setValue(i,spec[i].def);};
        lead.onClick=[this]{setValue(channel,2);refresh();};
    }
    void applyTheme(const Theme& t){
        accent=t.accent;
        close.setColour(TextButton::buttonColourId,accent);
        for(auto& c:controls)c.setColour(Slider::trackColourId,accent);
        repaint();
    }
    void open(){
        close.setButtonText(uiText("Done","Готово"));
        reset.setButtonText(uiText("Reset","Сброс"));
        lead.setButtonText(uiText("Use Lead","На Lead"));
        setVisible(true);toFront(false);refresh();if(isShowing())grabKeyboardFocus();
    }
    void refresh(){
        const auto next=responseMode();
        if(mode!=next){mode=next;repaint();}
        const bool active=mode==Mode::strike||mode==Mode::modern||mode==Mode::classic;
        lead.setVisible(mode==Mode::otherChannel);
        reset.setEnabled(active);
        for(int i=0;i<rows;++i){
            auto& c=controls[i];c.setEnabled(active);
            // Host program changes can update parameters without notifying
            // slider attachments. Refresh the display without writing automation.
            if(!c.isMouseButtonDown()&&std::abs(c.getValue()-proc.read(first+i))>.001)
                links[i]->sendInitialUpdate();
        }
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void resized()override{
        auto b=card();
        for(int i=0;i<rows;i++)controls[i].setBounds(b.getX()+178,b.getY()+84+i*74,302,33);
        reset.setBounds(b.getX()+28,b.getBottom()-60,100,35);
        lead.setBounds(b.getRight()-267,b.getBottom()-60,111,35);
        close.setBounds(b.getRight()-144,b.getBottom()-60,116,35);
    }
    void paint(Graphics& g)override{
        auto b=card();int x=b.getX()+28,y=b.getY();
        g.fillAll(Colour(0xbd080707));
        g.setGradientFill(ColourGradient(Colour(0xff2a2521),0,float(y),Colour(0xff161413),0,float(b.getBottom()),false));
        g.fillRoundedRectangle(b.toFloat(),14);
        g.setColour(Colour(0xff766151));g.drawRoundedRectangle(b.toFloat(),14,1);
        auto line=[&](const String& s,int top,int width,int h,Colour col,bool bold=false){
            g.setColour(col);g.setFont(FontOptions(float(h),bold?Font::bold:Font::plain));
            g.drawFittedText(s,x,y+top,width,27,Justification::centredLeft,1);
        };
        line(uiText("A · LEAD RESPONSE","A · ОТКЛИК КАНАЛА LEAD"),20,452,20,accent,true);
        const Colour muted(0xffc6b6a7);
        line(description(),49,452,15,muted);
        for(int i=0;i<rows;++i){
            line(spec[first+i].name,87+i*74,148,17,Colour(0xfff9ead4),true);
            constexpr const char* ru[]={"Срез низа перед перегрузом для плотного палм-мьюта.",
                "Подъём тихих нот для тэппинга и легато без изменения гейта.",
                "Подавление шороха струн. Ноль отключает обработку.",
                "Усиление атаки и контроль баса между ударами."};
            line(uiText(hints[i],ru[i]),117+i*74,452,15,muted);
        }
    }
};
}
