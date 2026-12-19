#pragma once
#include "GraphBlocks.h"
#include "GraphPaint.h"

namespace rift {
// A single view onto the existing two routes. Keeping the graph constrained to
// this topology makes every possible drop valid in existing RIFT projects.
class GraphView final:public juce::Component,private juce::Timer,private GraphBlocks {
    using Box=graph::Box;
    using Point=graph::Point;
    using Graphics=graph::Graphics;
    using String=graph::String;
    using Colour=graph::Colour;
    using Path=graph::Path;
    using Justify=graph::Justify;
    using Button=graph::Button;
    using Control=graph::Control;
    using Combo=juce::ComboBox;
    static constexpr auto quiet=juce::dontSendNotification;
    static constexpr float width=960,height=730;
    struct State {
        ParallelState lanes[2];
        ParallelState& operator[](int lane){return lanes[lane];}
        const ParallelState& operator[](int lane)const{return lanes[lane];}
        bool advanced()const{return lanes[0].route.advanced;}
        bool split()const{return advanced()&&lanes[1].on;}
        static bool same(const ParallelState& l,const ParallelState& r){
            return l.route.pack()==r.route.pack()&&l.head==r.head&&l.values==r.values&&
                   l.on==r.on&&l.solo==r.solo&&l.invert==r.invert&&
                   l.panA==r.panA&&l.panB==r.panB&&l.blend==r.blend;
        }
        bool operator==(const State& other)const{
            return same(lanes[0],other[0])&&same(lanes[1],other[1]);
        }
    };
    struct Slot {
        int lane=-1,index=-1;
        bool valid()const{return lane>=0&&index>=0;}
        bool operator==(Slot s)const{return lane==s.lane&&index==s.index;}
    };
    Processor& proc;
    State state;
    graph::Palette palette;
    Button advanced,split,done,solo[2],invert,undo,redo,reset,back,next,bypass,external;
    Control in[2],out[2],pan[2],blend;
    Combo head,voice,cab;
    std::array<Control,11> dials;
    std::array<int,11> ids{};
    std::vector<State> previous,future;
    juce::RangedAudioParameter* gesture=nullptr;
    bool sliding=false,coalesce=false,syncing=false,watching=false;
    int lane=0,block=Route::Amplifier,revision=-1,delaySamples=0;
    bool hasNAM=false,hasIR=false;
    float levels[2]{};
    Slot pressed,target,hover;
    bool onPower=false,dragging=false,patching=false;
    Point pointer;
    float scale()const{return juce::jmax(.01f,juce::jmin((getWidth()-16.f)/width,(getHeight()-14.f)/height));}
    Point origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Point local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    void place(juce::Component& c,Box b){c.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());}
    static Box node(Slot s){return {65.f+70*s.index,118.f+145*s.lane,60,82};}
    static Box powerArea(Slot s){return node(s).removeFromTop(29).removeFromRight(30);}
    static Box socket(int side){return graph::centre({side?930.f:30.f,231.5f},45,50);}
    static Slot hit(Point pt){
        for(int l=0;l<2;l++)for(int i=0;i<12;i++)
            if(node({l,i}).expanded(5,3).contains(pt))return {l,i};
        return {};
    }
    int selectedPosition()const{return position(state[lane].route,block);}
    bool locked(int l,int id)const{
        return l==0&&((id==Route::Amplifier&&hasNAM)||(id==Route::Cabinet&&hasIR));
    }
    bool copyAllowed(Slot to)const{
        return to.lane==lane||(!locked(lane,block)&&!locked(to.lane,block));
    }
    bool connected()const{return state.split()&&delaySamples>=0&&delaySamples<2048;}
    bool live(int l)const{
        if(!connected())return l==0;
        auto& b=state[1];
        return b.solo?b.solo==l+1:l?b.blend>0:b.blend<100;
    }
    State snapshot()const{
        State s;
        s[0].route=proc.route();s[0].head=proc.ampModel->getIndex();
        for(int i=0;i<rift::count;i++)s[0].values[i]=proc.read(i);
        s[1]=proc.parallel.settings();
        return s;
    }
    void cancel(){
        pressed=target={};
        dragging=patching=onPower=false;
        repaint();
    }
    void history(const State& old){
        if(previous.size()>=48)previous.erase(previous.begin());
        previous.push_back(old);future.clear();
    }
    void finishGesture(){
        if(gesture)gesture->endChangeGesture();
        gesture=nullptr;coalesce=sliding=false;
    }
    // Send only actual lane A changes as host gestures. All other controls
    // use the existing project state, just like the dedicated parallel panel.
    void publish(const State& s,bool record=true){
        if(s==state||syncing)return;
        if(!s[1].valid()||!s[0].route.valid())return;
        // A preset may have arrived after the last timer tick. Never submit
        // a stale full snapshot for B over the newly loaded settings.
        if(!State::same(state[1],proc.parallel.settings())||
           state[0].route.pack()!=proc.route().pack()){refresh();return;}
        if(record&&!coalesce){history(state);coalesce=sliding;}
        if(!State::same(s[1],state[1])){proc.parallel.configure(s[1]);proc.dirty();}
        for(int i=0;i<rift::count;i++)if(s[0].values[i]!=state[0].values[i]){
            auto* p=proc.pars[i];
            if(p!=gesture)p->beginChangeGesture();
            proc.write(i,s[0].values[i],true);
            if(p!=gesture)p->endChangeGesture();
        }
        if(s[0].head!=state[0].head){
            auto* p=proc.ampModel;
            p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(float(s[0].head)));p->endChangeGesture();
        }
        if(s[0].route.pack()!=state[0].route.pack())proc.changeRoute(s[0].route);
        state=snapshot();sync();
    }
    void recall(std::vector<State>& from,std::vector<State>& to){
        refresh();
        if(from.empty()||sliding)return;
        auto s=from.back();from.pop_back();to.push_back(state);cancel();publish(s,false);
    }
    void branch(bool enabled){
        auto s=state;
        if(enabled)s[0].route.advanced=true;
        s[1].on=enabled;publish(s);
    }
    void flip(){
        if(!state.advanced())return;
        auto s=state;s[lane].toggle(block);publish(s);
    }
    void shift(int offset){
        if(!state.advanced())return;
        auto s=state;
        s[lane].route.move(selectedPosition(),selectedPosition()+offset);
        publish(s);
    }
    void choose(int l,int id){
        lane=l;block=id;sync();
    }
    void refresh(bool force=false){
        auto s=snapshot();
        if(!(state==s)){
            // A preset, another editor or DAW automation supersedes the
            // local history. Undo must never overwrite that external edit.
            cancel();previous.clear();future.clear();
            state=s;force=true;
        }
        const int version=proc.rig.revision.load();
        if(version!=revision){
            auto config=proc.rig.setup();
            hasNAM=config.nam;hasIR=config.dual;
            revision=version;force=true;
        }
        if(delaySamples!=proc.getLatencySamples()){delaySamples=proc.getLatencySamples();force=true;}
        if(force)sync();
    }
    void timerCallback()override{
        refresh();
        for(int l=0;l<2;l++){
            float peak=std::max(levels[l]*.81f,proc.parallel.takePeak(l));
            if(peak<.0005f)peak=0;
            if(peak!=levels[l]){
                levels[l]=peak;
                auto b=Box(100.f,96.f+145*l,140.f,14.f)*scale();
                repaint(b.translated(origin().x,origin().y).getSmallestIntegerContainer().expanded(2));
            }
        }
    }
    void meter(bool watch){
        if(watching==watch)return;
        proc.parallel.watchMeters(watch);watching=watch;
        if(watch){
            for(int i=0;i<2;i++){proc.parallel.takePeak(i);levels[i]=0;}
            startTimerHz(24);
        }else stopTimer();
    }
    void sync(){
        juce::ScopedValueSetter<bool> guard(syncing,true);
        const auto& b=state[1];
        const auto& current=state[lane];
        const auto editable=state.advanced();
        advanced.setToggleState(editable,quiet);
        advanced.setButtonText(editable?"Advanced":"Go Advanced");
        split.setToggleState(state.split(),quiet);
        split.setButtonText(state.split()?"Split A + B":"Connect B");
        undo.available(!previous.empty());redo.available(!future.empty());
        const int pos=selectedPosition();
        back.available(editable&&pos>0);next.available(editable&&pos<11);
        reset.available(editable&&current.route.order!=Route::standard);
        reset.setButtonText(lane?"Reset B order":"Reset A order");
        bypass.available(editable);
        bypass.setButtonText(current.active(block)?"Bypass":"Enable");
        bypass.glow=palette.signal[lane];
        for(int i=0;i<2;i++){
            in[i].setValue(state[i].values[input],quiet);out[i].setValue(state[i].values[output],quiet);
            pan[i].setValue(i?b.panB:b.panA,quiet);
            solo[i].setToggleState(state.split()&&b.solo==i+1,quiet);
            solo[i].available(connected());
            enable(in[i],editable);enable(out[i],editable);enable(pan[i],editable);
        }
        invert.setToggleState(b.invert,quiet);invert.available(editable);
        blend.setValue(b.blend,quiet);
        enable(blend,editable&&!b.solo);
        head.setVisible(block==Route::Amplifier&&!locked(lane,block));
        voice.setVisible(head.isVisible());
        cab.setVisible(block==Route::Cabinet&&!locked(lane,block));
        external.setVisible(bool(editExternal)&&(block==Route::Equalizer||
            (lane==0&&(block==Route::Amplifier||block==Route::Cabinet))));
        external.setButtonText(block==Route::Equalizer?"Master":block==Route::Amplifier?"NAM":"IR");
        external.setTooltip(block==Route::Equalizer?"Open the master EQ after the two paths":"Open the external file editor");
        for(auto* c:{&head,&voice,&cab})c->setEnabled(editable);
        head.setSelectedId(current.head+1,quiet);
        voice.setSelectedId(1+int(current.values[channel]),quiet);
        cab.setSelectedId(1+int(current.values[cabType]),quiet);
        const int count=parameterCount(block);
        for(int i=0;i<int(dials.size());i++){
            auto& d=dials[i];
            d.setVisible(i<count);
            if(i>=count){ids[i]=-1;continue;}
            const int id=sliderIds[block][i];
            const auto& desc=spec[id];
            if(ids[i]!=id){
                ids[i]=id;
                d.setTitle(desc.name);
                d.setRange(desc.lo,desc.hi,desc.step);
                d.setDoubleClickReturnValue(true,desc.def);
                d.setNumDecimalPlacesToDisplay(desc.step>=1?0:desc.step<.1f?2:1);
                d.setTextValueSuffix(desc.unit[0]?String(" ")+desc.unit:String());
                d.bipolar=desc.lo<0&&desc.hi>0;
            }
            d.setComponentID(String(lane?"B-":"A-")+desc.key);
            d.tint(palette,lane);
            d.setValue(current.values[id],quiet);
            const bool available=!locked(lane,block)||block==Route::Cabinet;
            enable(d,editable&&available&&(id<tightness||current.values[channel]==2));
        }
        resized();repaint();
    }
    static void enable(Control& d,bool yes){d.setEnabled(yes);d.setAlpha(yes?1.f:.38f);}
    void button(Button& b,const String& id,const String& title,const String& tip,std::function<void()> click){
        b.setComponentID(id);b.setButtonText(title);b.setTooltip(tip);b.onClick=std::move(click);
        b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(b);
    }
    void control(Control& s,int l,int id,int dial=-1){
        // Negative IDs select the two mixer controls or a dynamic dial.
        auto param=[this,id,dial]{return dial>=0?ids[dial]:id;};
        auto which=[this,l,dial]{return dial>=0?lane:l;};
        s.onDragStart=[this,param,which]{
            if(syncing)return;
            finishGesture();sliding=true;
            if(which()==0&&param()>=0){
                gesture=proc.pars[param()];gesture->beginChangeGesture();
            }
        };
        s.onDragEnd=[this]{finishGesture();};
        s.onValueChange=[this,&s,param,which]{
            if(syncing)return;
            auto nextState=state;
            const int i=param(),l=which();
            float n=float(s.getValue());
            if(i>=0)nextState[l].values[i]=n;
            else if(i==-2)(l?nextState[1].panB:nextState[1].panA)=n;
            else if(i==-3)nextState[1].blend=n;
            publish(nextState);
        };
        addAndMakeVisible(s);
        if(dial>=0)return;
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setComponentID(id==-3?"blend":String(l?"B-":"A-")+(id==-2?"pan":spec[id].key));
        if(id==-2){
            s.setTitle("Pan");s.bipolar=true;s.setRange(-100,100,1);s.setDoubleClickReturnValue(true,0);
            s.textFromValueFunction=[](double n){return n==0?String("C"):String(n<0?"L ":"R ")+String(std::abs(int(n)));};
        }else if(id==-3){
            s.setTitle("Blend");s.setRange(0,100,1);s.setDoubleClickReturnValue(true,50);
            s.textFromValueFunction=[](double n){return String(100-int(n))+"% A  /  "+String(int(n))+"% B";};
        }else{
            s.setTitle(spec[id].name);s.setRange(spec[id].lo,spec[id].hi,spec[id].step);
            s.setNumDecimalPlacesToDisplay(1);s.setDoubleClickReturnValue(true,spec[id].def);s.setTextValueSuffix(" dB");
        }
    }
    void combo(Combo& c,const char* id,int param,const char* const* names,int size){
        c.setComponentID(id);c.setJustificationType(Justify::centred);
        for(int i=0;i<size;i++)c.addItem(names[i],i+1);
        c.onChange=[this,&c,param]{
            if(syncing||c.getSelectedId()<=0)return;
            auto s=state;
            if(param<0)s[lane].head=c.getSelectedId()-1;
            else s[lane].values[param]=float(c.getSelectedId()-1);
            publish(s);
        };
        addAndMakeVisible(c);
    }
    void trace(Graphics& g,Point a,Point b,Colour color,bool dotted=false){
        const float span=(b.x-a.x)*.58f;
        Path p;p.startNewSubPath(a);
        p.cubicTo(a.x+span,a.y,b.x-span,b.y,b.x,b.y);
        g.setColour(color.withAlpha(.12f));graph::stroke(g,p,7.f);
        g.setColour(color);
        if(dotted){
            Path dashes;const float dash[]={4,4};
            juce::PathStrokeType(2.f).createDashedStroke(dashes,p,dash,2);
            g.fillPath(dashes);
        }else graph::stroke(g,p,2.2f);
    }
    void drawLane(Graphics& g,int l){
        using namespace graph;
        const auto& c=palette;
        const auto& s=state[l];
        const float y=145.f*l;
        const bool passing=live(l)&&state[0].values[power]>.5f;
        const auto colour=c.signal[l];
        const auto wire=passing?colour:c.edge;
        auto badge=Box(65,74+y,33,33);
        plate(g,badge,colour,colour,6);
        label(g,badge,l?"B":"A",22,c.dark);
        String text=locked(l,Route::Amplifier)?"NAM":String(headNames[s.head])+" / "+channels[int(s.values[channel])];
        label(g,{107,69+y,137,28},text,16.5f,c.ink,Justify::centredLeft);
        float db=juce::Decibels::gainToDecibels(levels[l],-60.f);
        for(int i=0;i<24;i++){
            g.setColour(db>i*2.5f-60?(i<22?colour:Colour(0xffff7463)):c.edge);
            g.fillRoundedRectangle(107+5.5f*i,99+y,4,6,1);
        }
        const float cy=node({l,0}).getCentreY();
        trace(g,socket(0).getCentre(),{65,cy},wire,l&&!connected());
        trace(g,{895,cy},socket(1).getCentre(),wire,l&&!connected());
        for(int i=0;i<11;i++){
            float x=node({l,i}).getRight();
            g.setColour(wire);g.drawLine(x,cy,x+10,cy,1.8f);
            Path arrow;arrow.addTriangle(x+3,cy-3,x+8,cy,x+3,cy+3);g.fillPath(arrow);
        }
    }
    void drawBlock(Graphics& g,Box box,Slot slot,int id,bool floating=false){
        using namespace graph;
        auto& c=palette;
        bool selected=id==block&&slot.lane==lane;
        bool active=state[slot.lane].active(id);
        bool over=slot==hover&&!dragging&&!patching;
        auto colour=c.signal[slot.lane];
        auto fill=active?c.raised:c.panel;
        if(selected||floating)fill=fill.interpolatedWith(colour,.18f);
        auto rim=selected||floating?colour:over?c.ink:active?colour.withAlpha(.45f):c.edge;
        auto light=active?colour:c.muted.withAlpha(.62f);
        g.setColour(juce::Colours::black.withAlpha(.35f));
        g.fillRoundedRectangle(box.translated(0,floating?7:3),8);
        plate(g,box,fill,rim,8,selected?2.f:1.f);
        label(g,box.withHeight(25).withWidth(32),String(slot.index+1).paddedLeft('0',2),
              13.5f,selected?colour:c.muted);
        const auto p=box.getTopRight().translated(-14,13);
        if(active){g.setColour(light.withAlpha(.13f));g.fillEllipse(centre(p,19,19));}
        Path led;
        led.addCentredArc(p.x,p.y,5.25f,5.25f,0,.62f,5.66f,true);
        led.startNewSubPath(p.x,p.y-6.5f);led.lineTo(p.x,p.y);
        g.setColour(light);stroke(g,led,1.85f);
        glyph(g,box.getCentre(),id,light);
        const char* text=locked(slot.lane,id)?(id==Route::Amplifier?"NAM":"IR"):shortNames[id];
        label(g,box.withTrimmedTop(54).reduced(2,0),text,16.6f,selected||active?c.ink:c.muted);
    }
    void drawGraph(Graphics& g){
        using namespace graph;
        auto& c=palette;
        g.setColour(c.dark);
        g.fillRect(Box(1,63,958,296));
        g.setColour(c.edge.withAlpha(.42f));
        const auto clip=g.getClipBounds().expanded(3);
        for(int y=70;y<353;y+=14)for(int x=20;x<954;x+=14)
            if(clip.contains(x,y))g.fillEllipse(x,y,1.6f,1.6f);
        for(int l=0;l<2;l++){
            drawLane(g,l);
            Route r=state[l].route;
            bool preview=dragging&&target.valid()&&target.lane==l&&copyAllowed(target);
            if(preview)r.move(position(r,block),target.index);
            for(int i=0;i<12;i++){
                Slot s{l,i};auto b=node(s);
                if(!clip.intersects(b.toNearestInt()))continue;
                if(preview&&i==target.index){
                    auto color=c.signal[l];
                    plate(g,b,c.dark,color,8,2);
                    label(g,b.translated(0,l?19.f:-19.f),l==lane?"Move":"Copy",16,color);
                }else drawBlock(g,b,s,r.order[i]);
            }
        }
        for(int i=0;i<2;i++){
            const auto p=socket(i).getCentre();
            const auto color=state.split()?c.signal[1]:c.signal[0];
            g.setColour(c.dark);g.fillEllipse(centre(p,32,32));
            g.setColour(color);g.drawEllipse(centre(p,31,31),2);
            if(i==0){
                g.drawLine(p.x-7,p.y,p.x+7,p.y,2);
                if(!state.split())g.drawLine(p.x,p.y-7,p.x,p.y+7,2);
            }else{
                Path symbol;symbol.startNewSubPath(p.x-5,p.y-7);symbol.lineTo(p.x+5,p.y);symbol.lineTo(p.x-5,p.y+7);
                stroke(g,symbol,2.5f);
            }
            label(g,centre(p.translated(0,29),58,22),i?"MIX":"IN",14,c.muted);
        }
        if(patching)trace(g,socket(0).getCentre(),pointer,c.signal[1]);
        if(dragging){
            Slot s=target.valid()?target:pressed;
            auto at=pointer.translated(0,s.lane? -44.f:44.f);
            at.x=juce::jlimit(34.f,width-34.f,at.x);at.y=juce::jlimit(106.f,315.f,at.y);
            drawBlock(g,node(s).withCentre(at),s,block,true);
        }
    }
    String hint()const{
        if(patching)return "Drop the cable on lane B to connect the second path.";
        if(dragging&&target.valid()){
            if(!copyAllowed(target))return "External NAM and IR stay in A. Move this block within its own lane.";
            return String(lane==target.lane?"Move ":"Copy ")+names[block]+" to "+(target.lane?"B":"A")+
                   "  /  slot "+String(target.index+1)+(lane!=target.lane?"    /    Replaces the matching block":"");
        }
        if(!state.advanced())return "Preview only. Choose Go Advanced to edit the saved routes.";
        if(state[0].values[power]<.5f)return "RIFT power is off. Turn it on in the main window to hear the graph.";
        if(state.split()&&!connected())return "The reported latency is outside the mixer range. Only A is audible.";
        if(locked(lane,block))return block==Route::Amplifier?"The NAM capture replaces the native amplifier.":"The dual cabinet mixer supplies the speakers for lane A.";
        if(lane&&!state.split())return "Editing B offline. Choose Connect B to hear both paths.";
        return "Drag within a lane to reorder. Drag across lanes to copy a block. Double-click a knob to reset.";
    }
public:
    std::function<void(int)> editExternal;
    explicit GraphView(Processor& p):proc(p){
        setComponentID("graphView");setTitle("Signal graph");setWantsKeyboardFocus(true);
        ids.fill(-1);
        button(advanced,"advanced","Advanced","Switch between Simple and Advanced", [this]{
            auto s=state;s[0].route.advanced=!s.advanced();publish(s);
        });
        button(split,"split","Connect B","Connect or disconnect lane B", [this]{branch(!state.split());});
        button(done,"done","Done","Close the graph (Esc)",[this]{setVisible(false);});
        button(undo,"undo","Undo","Undo the last graph edit",[this]{recall(previous,future);});
        button(redo,"redo","Redo","Redo the last graph edit",[this]{recall(future,previous);});
        button(invert,"invert","Invert B","Reverse B polarity",[this]{auto s=state;s[1].invert=!s[1].invert;publish(s);});
        button(reset,"reset","Reset order","Restore the selected lane's original block order",[this]{
            auto s=state;s[lane].route.order=Route::standard;publish(s);
        });
        button(back,"earlier","Earlier","Move one slot left",[this]{shift(-1);});
        button(next,"later","Later","Move one slot right",[this]{shift(1);});
        button(bypass,"bypass","Bypass","Toggle the selected block (Space)",[this]{flip();});
        button(external,"external","NAM","Open the external file editor",[this]{
            if(editExternal){setVisible(false);editExternal(block==Route::Equalizer?3:block==Route::Amplifier?0:1);}
        });
        for(int i=0;i<2;i++){
            button(solo[i],i?"soloB":"soloA",i?"Solo B":"Solo A","Listen to one lane",[this,i]{
                auto s=state;s[1].solo=s[1].solo==i+1?0:i+1;publish(s);
            });
            control(in[i],i,input);control(out[i],i,output);control(pan[i],i,-2);
        }
        control(blend,1,-3);
        for(int i=0;i<int(dials.size());i++)control(dials[i],0,-1,i);
        combo(head,"head",-1,headNames,headCount);
        combo(voice,"channel",channel,channels,3);
        combo(cab,"cabinet",cabType,cabs,3);
        applyTheme(proc.palette());refresh(true);
    }
    ~GraphView()override{meter(false);finishGesture();}
    void open(){
        cancel();refresh(true);setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        meter(isVisible());
        if(!isVisible()){cancel();finishGesture();}
    }
    void applyTheme(const Theme& theme){
        palette.set(theme);
        for(auto* child:getChildren())if(auto* b=dynamic_cast<Button*>(child)){
            b->palette=palette;
            b->glow=palette.signal[b==&split||b==&solo[1]||b==&invert];
        }
        for(auto* c:{&head,&voice,&cab}){
            c->setColour(Combo::backgroundColourId,palette.dark);
            c->setColour(Combo::textColourId,palette.ink);
            c->setColour(Combo::arrowColourId,palette.signal[0]);
            c->setColour(Combo::outlineColourId,palette.edge);
        }
        for(int i=0;i<2;i++){
            in[i].tint(palette,i);out[i].tint(palette,i);pan[i].tint(palette,i);
        }
        for(auto& d:dials)d.tint(palette,lane);
        blend.tint(palette,1);repaint();
    }
    void resized()override{
        place(advanced,{546,12,138,39});place(split,{694,12,138,39});place(done,{842,12,97,39});
        for(int i=0;i<2;i++){
            float y=67.f+145*i;
            place(in[i],{258,y,157,44});place(out[i],{436,y,161,44});place(pan[i],{616,y,159,44});
            place(solo[i],{798,y+4,97,36});
        }
        place(blend,{24,364,300,44});place(invert,{340,369,116,36});
        place(undo,{582,369,83,36});place(redo,{673,369,83,36});place(reset,{767,369,171,36});
        place(head,{240,429,137,40});place(voice,{385,429,115,40});
        place(cab,{240,429,260,40});place(external,{509,429,81,40});
        place(back,{604,429,103,40});place(next,{715,429,103,40});place(bypass,{826,429,112,40});
        const int n=parameterCount(block);
        const int rows=n>6?2:1,cols=(n+rows-1)/rows;
        const float w=std::min(200.f,910.f/cols),h=206.f/rows;
        for(int i=0;i<n;i++){
            const int row=i/cols,count=std::min(cols,n-row*cols);
            place(dials[i],Box(480+(i%cols-count*.5f)*w,481+row*h,w,h).reduced(3,2));
        }
    }
    void paint(Graphics& g)override{
        using namespace graph;
        const auto& c=palette;
        g.fillAll(Colour(0xe0080707));
        g.addTransform(juce::AffineTransform::scale(scale()).translated(origin().x,origin().y));
        plate(g,{0,0,width,height},c.base,c.edge,15,1.5f);
        for(int i=0;i<2;i++){
            trace(g,{25,31},{54,22.f+i*18},c.signal[i]);
            g.setColour(c.signal[i]);g.fillEllipse(50,18+i*18,8,8);
        }
        label(g,{70,8,225,47},"SIGNAL GRAPH",24,c.ink,Justify::centredLeft,true,.055f);
        const auto title=!state.advanced()?"SIMPLE  /  PREVIEW":!connected()?"SERIAL  /  A":
                         state[1].solo==1?"SOLO  /  A":state[1].solo==2?"SOLO  /  B":"PARALLEL  /  A + B";
        label(g,{298,9,230,45},title,16,c.muted,Justify::centredLeft,true,.06f);
        drawGraph(g);
        if(delaySamples>0&&connected())
            label(g,{458,366,119,40},"B +"+String(delaySamples)+" smp",15,c.muted);
        g.setColour(c.edge);
        for(float y:{62.f,359.f,417.f,694.f})g.drawLine(1,y,width-1,y);
        const auto colour=c.signal[lane];
        plate(g,{23,432,34,34},colour,colour,6);
        label(g,{23,432,34,34},lane?"B":"A",22,c.dark);
        label(g,{69,426,161,46},names[block],23,c.ink,Justify::centredLeft);
        if(locked(lane,block))label(g,{242,430,250,39},block==Route::Amplifier?"NAM capture":"Dual cabinet",18,colour);
        else if(block!=Route::Amplifier&&block!=Route::Cabinet)
            label(g,{242,430,250,39},state[lane].active(block)?"ACTIVE":"BYPASSED",16,colour,Justify::centredLeft,true,.055f);
        label(g,{20,695,920,34},hint(),16.5f,c.muted,Justify::centred,false);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        const auto p=local(e);const auto s=hit(p);
        if(!(s==hover)){hover=s;repaint();}
        setMouseCursor(socket(0).contains(p)||(s.valid()&&powerArea(s).contains(p))?
                       juce::MouseCursor::PointingHandCursor:s.valid()?juce::MouseCursor::DraggingHandCursor:
                       juce::MouseCursor::NormalCursor);
    }
    void mouseExit(const juce::MouseEvent&)override{hover={};repaint();}
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        refresh();cancel();
        pointer=local(e);
        if(!Box(0,0,width,height).contains(pointer)){setVisible(false);return;}
        if(socket(0).contains(pointer)){patching=true;return;}
        pressed=hit(pointer);
        if(!pressed.valid())return;
        onPower=powerArea(pressed).contains(pointer);
        choose(pressed.lane,state[pressed.lane].route.order[pressed.index]);
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(!patching&&(!pressed.valid()||onPower||!state.advanced()))return;
        if(!dragging&&e.getDistanceFromDragStart()<4)return;
        dragging=!patching;pointer=local(e);target=hit(pointer);repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        refresh();
        auto p=local(e);
        const Slot to=hit(p);
        if(patching){
            cancel();
            if(socket(0).contains(p))branch(!state.split());
            else if(to.lane==1)branch(true);
            return;
        }
        if(!pressed.valid())return;
        const bool toggle=onPower&&powerArea(pressed).contains(p);
        const bool move=dragging&&to.valid()&&copyAllowed(to);
        cancel();
        if(toggle)flip();
        else if(move){
            auto s=state;
            if(to.lane==lane)s[lane].route.move(selectedPosition(),to.index);
            else copyBlock(state[lane],s[to.lane],block,to.index);
            publish(s);
            choose(to.lane,block);
        }
    }
    bool keyPressed(const juce::KeyPress& k)override{
        using K=juce::KeyPress;
        if(k==K::escapeKey){
            if(pressed.valid()||patching)cancel();
            else setVisible(false);
            return true;
        }
        if(pressed.valid()||patching||sliding)return false;
        if(k.getModifiers().isCommandDown()&&(k.getKeyCode()=='Z'||k.getKeyCode()=='z')){
            if(k.getModifiers().isShiftDown())recall(future,previous);
            else recall(previous,future);
            return true;
        }
        if(k==K::spaceKey){flip();return true;}
        if(k==K::upKey||k==K::downKey){
            int l=k==K::upKey?0:1;choose(l,state[l].route.order[selectedPosition()]);return true;
        }
        if(k.getKeyCode()==K::leftKey||k.getKeyCode()==K::rightKey){
            int d=k.getKeyCode()==K::leftKey?-1:1;
            if(k.getModifiers().isShiftDown())shift(d);
            else choose(lane,state[lane].route.order[juce::jlimit(0,11,selectedPosition()+d)]);
            return true;
        }
        return false;
    }
};
}
