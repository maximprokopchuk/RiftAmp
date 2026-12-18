#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "ParallelRig.h"
#include "Theme.h"

namespace rift {
// Lane A keeps the regular controls and automation. This overlay edits B and
// the split/merge mixer without commandeering any of the lane A parameters.
class ParallelView final:public juce::Component,private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Point=juce::Point<float>;
    using Graphics=juce::Graphics;
    using Colour=juce::Colour;
    using String=juce::String;
    using Button=juce::TextButton;
    using Slider=juce::Slider;
    using Combo=juce::ComboBox;
    static constexpr auto quiet=juce::dontSendNotification;
    Processor& proc;
    ParallelState state;
    Button enable{"Parallel off"},done{"Done"},soloA{"Solo A"},soloB{"Solo B"},invert{"Invert B"};
    Button copy{"Copy A"},earlier{"Earlier"},later{"Later"},bypass{"Bypass"},reset{"Reset order"};
    Combo head,voice,cab,patch;
    Slider panA,panB,blend,inGain,outGain;
    std::array<Slider,11> parameters;
    std::array<int,11> ids{};
    int selected=Route::Amplifier,pressed=-1,drop=-1,hot=-1;
    int latency=0;
    bool led=false,advanced=false;
    Colour accent,ink,muted,edge,bg,panel,raised,dark;
    static constexpr float width=960,height=700;
    static constexpr const char* shortNames[]={"Gate","Pitch","Octave","Phase","Fuzz","Drive","Amp","Cab","EQ","Chorus","Delay","Verb"};
    static constexpr const char* names[]={"Gate","Transpose","Octave","Phaser","Fuzz","Overdrive","Amplifier","Cabinet","Graphic EQ","Chorus","Delay","Reverb"};
    static constexpr int sliderIds[][11]={
        {gate,-1},{transpose,-1},{octaveMix,-1},{phaseSpeed,phaseMix,-1},
        {fuzzAmount,fuzzTone,-1},{drive,tone,level,-1},
        {gain,bass,mid,treble,presence,depth,master,tightness,sensitivity,stringNoise,impact},
        {mic,lowCut,highCut,space,-1},{band0,band1,band2,band3,band4,band5,band6,band7,band8,-1},
        {chorusRate,chorusMix,-1},{timeMs,feedback,delayMix,-1},{decay,damp,verbMix,-1}
    };
    float scale()const{return juce::jmax(.01f,juce::jmin((getWidth()-20.f)/width,(getHeight()-16.f)/height));}
    Point origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Point local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    void place(juce::Component& c,Box b){c.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());}
    static Box block(int i){return {30.f+75.5f*i,347,69.5f,64};}
    static Box ledArea(int i){return block(i).removeFromTop(31).removeFromRight(35);}
    static int hit(Point p){
        for(int i=0;i<12;i++)if(block(i).expanded(3,0).contains(p))return i;
        return -1;
    }
    int position()const{
        auto& order=state.route.order;
        return int(std::find(order.begin(),order.end(),selected)-order.begin());
    }
    static void text(Graphics& g,Box b,const String& s,float h,Colour c,bool bold=true,
                     int align=juce::Justification::centredLeft,float tracking=.01f){
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(h,bold?juce::Font::bold:juce::Font::plain))
                             .withExtraKerningFactor(tracking));
        g.drawFittedText(s,b.toNearestInt(),juce::Justification(align),1,.7f);
    }
    static void plate(Graphics& g,Box b,Colour colour,Colour rim,float radius=8){
        g.setColour(colour);g.fillRoundedRectangle(b,radius);
        g.setColour(rim);g.drawRoundedRectangle(b,radius,1.3f);
    }
    void submit(){
        if(proc.parallel.configure(state))proc.dirty();
        else state=proc.parallel.settings();
        sync();
    }
    static bool equal(const ParallelState& x,const ParallelState& y){
        return x.on==y.on&&x.invert==y.invert&&x.solo==y.solo&&x.blend==y.blend&&
               x.panA==y.panA&&x.panB==y.panB&&x.head==y.head&&
               x.route.pack()==y.route.pack()&&x.values==y.values;
    }
    void timerCallback()override{
        const auto next=proc.parallel.settings();
        if(!equal(next,state)||proc.getLatencySamples()!=latency||
           proc.route().advanced!=advanced){
            if(next.route.pack()!=state.route.pack())pressed=drop=-1;
            state=next;sync();
        }
    }
    void changeOrder(int from,int to){
        if(!juce::isPositiveAndBelow(from,12)||!juce::isPositiveAndBelow(to,12)||from==to)return;
        state.route.move(from,to);submit();
    }
    void copyMain(){
        for(int i=0;i<rift::count;i++)state.values[i]=proc.read(i);
        state.values[power]=1;
        state.head=proc.ampModel->getIndex();
        state.route=proc.route();state.route.advanced=true;
        submit();
    }
    void sync(){
        advanced=proc.route().advanced;
        latency=proc.getLatencySamples();
        enable.setToggleState(state.on,quiet);
        enable.setButtonText(state.on?"Parallel on":"Parallel off");
        soloA.setToggleState(state.solo==1,quiet);
        soloB.setToggleState(state.solo==2,quiet);
        invert.setToggleState(state.invert,quiet);
        panA.setValue(state.panA,quiet);panB.setValue(state.panB,quiet);
        blend.setValue(state.blend,quiet);
        blend.setEnabled(state.solo==0);
        head.setSelectedId(state.head+1,quiet);
        voice.setSelectedId(1+int(state.values[channel]),quiet);
        cab.setSelectedId(1+int(state.values[cabType]),quiet);
        patch.setSelectedId(0,quiet);
        inGain.setValue(state.values[input],quiet);outGain.setValue(state.values[output],quiet);
        earlier.setEnabled(position()>0);later.setEnabled(position()<11);
        bypass.setButtonText(state.active(selected)?"Bypass":"Enable");
        reset.setEnabled(state.route.order!=Route::standard);
        bool show=true;
        for(int i=0;i<11;i++){
            int id=sliderIds[selected][i];
            show=show&&id>=0;
            auto& control=parameters[i];
            control.setVisible(show);
            if(!show){ids[i]=-1;continue;}
            if(ids[i]!=id){
                ids[i]=id;
                const auto& s=spec[id];
                control.setTitle(s.name);control.setComponentID(String("laneB-")+s.key);
                control.setRange(s.lo,s.hi,s.step);
                control.setDoubleClickReturnValue(true,s.def);
                control.setTextValueSuffix(s.unit[0]?String(" ")+s.unit:String());
                control.setNumDecimalPlacesToDisplay(s.step>=1?0:id==phaseSpeed||id==chorusRate?2:1);
            }
            control.setValue(state.values[id],quiet);
            // The Lead input controls only affect the high gain channel.
            control.setEnabled(id<tightness||state.values[channel]==2);
        }
        repaint();
    }
    void setup(Slider& s,const char* id,double lo,double hi,double step,double initial){
        s.setComponentID(id);
        s.setSliderStyle(Slider::LinearHorizontal);
        s.setRange(lo,hi,step);s.setDoubleClickReturnValue(true,initial);
        addAndMakeVisible(s);
    }
    void drawMixer(Graphics& g){
        using J=juce::Justification;
        const bool running=state.on&&advanced&&latency>=0&&latency<2048;
        auto wire=running?accent:muted;
        auto line=[&](float x,float y,float a,float b){g.setColour(wire);g.drawLine(x,y,a,b,2);};
        auto jack=[&](float x,float y){
            g.setColour(dark);g.fillEllipse(x-8,y-8,16,16);
            g.setColour(wire);g.drawEllipse(x-8,y-8,16,16,2);g.fillEllipse(x-3,y-3,6,6);
        };
        line(43,150,81,150);line(81,114,81,186);
        line(623,114,623,186);line(623,150,663,150);
        jack(43,150);
        text(g,{16,163,53,22},"IN",14,muted,true,J::centred,.08f);
        for(int i=0;i<2;i++){
            float y=114+72*i;
            line(81,y,623,y);
            const bool live=i?running&&state.solo!=1&&(state.solo==2||state.blend>0):
                             !running||state.solo==1||(state.solo!=2&&state.blend<100);
            const Colour c=live?accent:muted;
            plate(g,{108,y-29,487,58},live?raised:panel,live?accent.withAlpha(.46f):edge);
            g.setColour(c);g.fillRoundedRectangle(122,y-17,34,34,6);
            text(g,{122,y-17,34,34},i?"B":"A",24,dark,true,J::centred);
            text(g,{171,y-19,137,37},i?headNames[state.head]:"Main rig",20,live?ink:muted);
            text(g,{303,y-17,50,34},"Pan",17,muted,false);
        }
        plate(g,{652,85,277,130},panel,edge);
        text(g,{671,92,228,27},"B  /  BLEND",16,accent,true,J::centredLeft,.08f);
        text(g,{665,165,116,43},latency>0&&latency<2048?"B +"+String(latency)+" smp":"Polarity",16,muted,false,J::centred);
    }
    void drawRoute(Graphics& g){
        using J=juce::Justification;
        Route route=state.route;
        if(drop>=0)route.move(pressed,drop);
        for(int i=0;i<12;i++){
            int id=route.order[i];
            auto b=block(i);
            bool current=id==selected,active=state.active(id);
            if(i<11){
                g.setColour(muted);
                g.drawLine(b.getRight(),b.getCentreY(),block(i+1).getX(),b.getCentreY(),2);
            }
            plate(g,b,current?raised.interpolatedWith(accent,.14f):active?raised:bg,
                  current?accent:hot==i?muted:edge);
            text(g,b.withHeight(32).withTrimmedLeft(10),String(i+1).paddedLeft('0',2),
                 15,current?accent:muted);
            const auto p=ledArea(i).getCentre();
            if(active){
                g.setColour(accent.withAlpha(.16f));g.fillEllipse(p.x-10,p.y-10,20,20);
            }
            g.setColour(active?accent:muted);
            juce::Path arc;
            arc.addCentredArc(p.x,p.y,5.4f,5.4f,0,.62f,5.66f,true);
            arc.startNewSubPath(p.x,p.y-7);arc.lineTo(p.x,p.y);
            g.strokePath(arc,juce::PathStrokeType(1.9f));
            text(g,b.withTrimmedTop(24),shortNames[id],17,active||current?ink:muted,true,J::centred);
            if(current){
                g.setColour(accent);g.fillRoundedRectangle(b.getCentreX()-15,b.getBottom()-3,30,3,1.5f);
            }
        }
        const int pos=drop>=0?drop:position();
        text(g,{32,430,45,43},String(pos+1).paddedLeft('0',2),22,accent);
        text(g,{80,429,206,45},names[selected],24,ink);
        text(g,{287,429,118,45},state.active(selected)?"ACTIVE":"BYPASSED",16,
             state.active(selected)?accent:muted,true,J::centredLeft,.05f);
    }
    static Box controlArea(int i){return {29.f+303*(i%3),491.f+50*(i/3),294,42};}
    void drawControls(Graphics& g){
        for(int i=0;i<11;i++){
            if(ids[i]<0)continue;
            const auto name=ids[i]==lowCut?"Low cut":ids[i]==highCut?"High cut":spec[ids[i]].name;
            text(g,controlArea(i).withWidth(106),name,17,parameters[i].isEnabled()?ink:muted,false);
        }
        if(selected==Route::Amplifier&&state.values[channel]!=2)
            text(g,controlArea(11),"Select Lead to adjust response.",16,muted,false);
        else if(selected==Route::Amplifier)
            text(g,controlArea(11),"Native amp  /  Lane B",16,muted,false);
        else if(selected!=Route::Equalizer){
            text(g,{30,624,880,38},"Drag a block to change the order. The power icon bypasses that block.",17,muted,false);
        }
    }
public:
    explicit ParallelView(Processor& p):proc(p){
        setComponentID("parallelView");setTitle("Parallel rig");setWantsKeyboardFocus(true);
        ids.fill(-1);
        for(auto* b:{&enable,&done,&soloA,&soloB,&invert,&copy,&earlier,&later,&bypass,&reset}){
            b->setComponentID(b->getButtonText());b->setMouseCursor(juce::MouseCursor::PointingHandCursor);
            addAndMakeVisible(b);
        }
        enable.setComponentID("parallelOn");enable.onClick=[this]{state.on=!state.on;submit();};
        done.onClick=[this]{setVisible(false);};
        soloA.onClick=[this]{state.solo=state.solo==1?0:1;submit();};
        soloB.onClick=[this]{state.solo=state.solo==2?0:2;submit();};
        invert.onClick=[this]{state.invert=!state.invert;submit();};
        copy.setTooltip("Copy A's native head, parameter values and block order into B. External NAM and IR stay in A.");
        copy.onClick=[this]{copyMain();};
        earlier.onClick=[this]{changeOrder(position(),position()-1);};
        later.onClick=[this]{changeOrder(position(),position()+1);};
        bypass.onClick=[this]{state.toggle(selected);submit();};
        reset.onClick=[this]{state.route.order=Route::standard;submit();};
        for(auto* c:{&head,&voice,&cab,&patch}){
            c->setJustificationType(juce::Justification::centred);
            addAndMakeVisible(c);
        }
        head.setComponentID("headB");voice.setComponentID("channelB");cab.setComponentID("cabB");patch.setComponentID("presetB");
        for(int i=0;i<headCount;i++)head.addItem(headNames[i],i+1);
        for(int i=0;i<3;i++){voice.addItem(channels[i],i+1);cab.addItem(cabs[i],i+1);}
        patch.setTextWhenNothingSelected("Load preset");
        for(int i=0;i<numPresets;i++)patch.addItem(presets[i],i+1);
        head.onChange=[this]{if(head.getSelectedId()){state.head=head.getSelectedId()-1;submit();}};
        voice.onChange=[this]{if(voice.getSelectedId()){state.values[channel]=float(voice.getSelectedId()-1);submit();}};
        cab.onChange=[this]{if(cab.getSelectedId()){state.values[cabType]=float(cab.getSelectedId()-1);submit();}};
        patch.onChange=[this]{
            if(patch.getSelectedId()){
                const int index=patch.getSelectedId()-1;
                state.values=preset(index);state.head=index<9?0:(index-9)/5;
                state.route={Route::standard,0,true};submit();
            }
        };
        setup(panA,"panA",-100,100,1,0);setup(panB,"panB",-100,100,1,0);
        for(auto* panning:{&panA,&panB}){
            panning->textFromValueFunction=[](double n){
                return n==0?String("C"):String(n<0?"L":"R")+String(std::abs(int(n)));
            };
            panning->valueFromTextFunction=[](String text){
                return text.startsWithIgnoreCase("L")?-text.substring(1).getDoubleValue():
                       text.startsWithIgnoreCase("R")?text.substring(1).getDoubleValue():text.getDoubleValue();
            };
        }
        panA.onValueChange=[this]{state.panA=float(panA.getValue());submit();};
        panB.onValueChange=[this]{state.panB=float(panB.getValue());submit();};
        setup(blend,"parallelBlend",0,100,1,50);blend.setTextValueSuffix("%");
        blend.onValueChange=[this]{state.blend=float(blend.getValue());submit();};
        setup(inGain,"inputB",-24,24,.1,0);setup(outGain,"outputB",-36,12,.1,-6);
        inGain.setTextValueSuffix(" dB");outGain.setTextValueSuffix(" dB");
        inGain.onValueChange=[this]{state.values[input]=float(inGain.getValue());submit();};
        outGain.onValueChange=[this]{state.values[output]=float(outGain.getValue());submit();};
        for(int i=0;i<11;i++){
            auto& s=parameters[i];setup(s,"",0,10,.01,5);
            s.onValueChange=[this,i]{
                if(ids[i]>=0){state.values[ids[i]]=float(parameters[i].getValue());submit();}
            };
        }
        applyTheme(Theme::get(0));state=proc.parallel.settings();sync();
    }
    void applyTheme(const Theme& theme){
        accent=theme.accent;ink=theme.text;bg=theme.background;
        muted=theme.tint(0xffbeb4a6);edge=theme.tint(0xff514942);
        panel=theme.tint(0xff201d1b);raised=theme.tint(0xff332d28);dark=theme.tint(0xff0f0d0c);
        for(auto* child:getChildren()){
            if(auto* b=dynamic_cast<Button*>(child)){
                b->setColour(Button::buttonColourId,b==&done?accent:raised);
                b->setColour(Button::buttonOnColourId,accent);
                b->setColour(Button::textColourOffId,b==&done?dark:ink);
                b->setColour(Button::textColourOnId,dark);
            }
            if(auto* c=dynamic_cast<Combo*>(child)){
                c->setColour(Combo::backgroundColourId,dark);c->setColour(Combo::textColourId,ink);
                c->setColour(Combo::arrowColourId,accent);c->setColour(Combo::outlineColourId,edge);
            }
            if(auto* s=dynamic_cast<Slider*>(child)){
                s->setColour(Slider::trackColourId,accent);s->setColour(Slider::thumbColourId,ink);
                s->setColour(Slider::backgroundColourId,edge);
                s->setColour(Slider::textBoxTextColourId,ink);s->setColour(Slider::textBoxOutlineColourId,edge);
                s->setColour(Slider::textBoxBackgroundColourId,dark);
            }
        }
        repaint();
    }
    void open(){
        state=proc.parallel.settings();sync();
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        pressed=drop=hot=-1;
        if(isVisible())startTimerHz(12);else stopTimer();
    }
    void resized()override{
        auto slider=[&](Slider& s,Box b,float w){
            s.setTextBoxStyle(Slider::TextBoxRight,false,juce::roundToInt(w*scale()),juce::roundToInt(34*scale()));
            place(s,b);
        };
        place(enable,{653,15,151,42});place(done,{816,15,114,42});
        slider(panA,{341,93,154,42},56);slider(panB,{341,165,154,42},56);
        place(soloA,{506,94,77,40});place(soloB,{506,166,77,40});
        slider(blend,{664,118,249,42},70);
        place(invert,{789,168,123,36});
        place(head,{134,241,140,39});place(voice,{282,241,121,39});place(cab,{411,241,182,39});
        place(patch,{604,241,195,39});place(copy,{810,241,119,39});
        slider(inGain,{108,292,232,40},86);slider(outGain,{439,292,232,40},86);
        place(reset,{787,294,142,36});
        place(earlier,{560,431,113,40});place(later,{684,431,110,40});place(bypass,{806,431,124,40});
        for(int i=0;i<11;i++)slider(parameters[i],controlArea(i).withTrimmedLeft(105),83);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xd0060505));
        g.addTransform(juce::AffineTransform::scale(scale()).translated(origin().x,origin().y));
        plate(g,{0,0,width,height},bg,edge,18);
        for(float y:{70.f,229.f,483.f}){g.setColour(edge);g.drawLine(1,y,width-1,y);}
        text(g,{30,12,263,48},"PARALLEL RIG",26,ink,true,juce::Justification::centredLeft,.08f);
        const auto note=!advanced?"Switch to Advanced to hear lane B.":latency>=2048?"Latency too high. Lane A only.":
                        state.on?"A and B share the same dry input.":"Lane A only. Set up B before enabling.";
        text(g,{292,14,350,43},note,17,muted,false);
        drawMixer(g);
        text(g,{30,240,100,40},"LANE B",19,accent,true,juce::Justification::centredLeft,.08f);
        text(g,{31,292,79,40},"Input",17,ink,false);
        text(g,{352,292,90,40},"Output",17,ink,false);
        drawRoute(g);drawControls(g);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        auto p=local(e);int i=hit(p);
        if(hot!=i){hot=i;repaint();}
        setMouseCursor(i<0?juce::MouseCursor::NormalCursor:ledArea(i).contains(p)?
                       juce::MouseCursor::PointingHandCursor:juce::MouseCursor::DraggingHandCursor);
    }
    void mouseExit(const juce::MouseEvent&)override{hot=-1;repaint();}
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        const auto p=local(e);
        if(!Box(0,0,width,height).contains(p)){setVisible(false);return;}
        pressed=hit(p);drop=-1;
        if(pressed<0)return;
        led=ledArea(pressed).contains(p);selected=state.route.order[pressed];sync();
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(pressed<0||led||e.getDistanceFromDragStart()<4)return;
        drop=hit(local(e));repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        if(pressed<0)return;
        auto p=local(e);
        int start=pressed,to=drop;
        pressed=drop=-1;
        if(led&&ledArea(start).contains(p)){state.toggle(selected);submit();}
        else if(to>=0)changeOrder(start,hit(p));
        repaint();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        using K=juce::KeyPress;
        if(k==K::escapeKey){
            if(pressed>=0){pressed=drop=-1;repaint();}else setVisible(false);
            return true;
        }
        if(pressed>=0)return false;
        if(k==K::leftKey||k==K::rightKey){changeOrder(position(),position()+(k==K::leftKey?-1:1));return true;}
        if(k==K::spaceKey){state.toggle(selected);submit();return true;}
        return false;
    }
};
}
