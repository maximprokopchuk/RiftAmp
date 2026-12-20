#pragma once
#include "Flow.h"
#include "GraphPaint.h"
#include "GraphBlocks.h"
#include "PedalGuide.h"
#include <functional>

namespace rift {
// The owner supplies a snapshot and handles edits, undo and host gestures.
// No control holds a reference to a bank or a slot across a graph edit.
class FlowInspector final : public juce::Component {
    using Box=graph::Box;
    using String=juce::String;
    static constexpr auto quiet=juce::dontSendNotification;
    graph::Palette colours;
    graph::Control knobs[11];
    graph::Button choice[3],solo[2],invert[2];
    int params[11]{},used=0,selector=-1,dragging=-1,side=0;
    std::array<int,6> target{};
    bool mixing=false,syncing=false,staleDrag=false;
    String message;
    OnlineTone current;

    // Match the nearest enclosing split's colours, including nested arms.
    static int pathSide(const Flow& flow,int selected){
        int depth=0;
        for(int i=selected-1;i>=0;--i){
            const auto kind=flow.nodes[i].kind;
            if(kind==FlowNode::Mix)++depth;
            else if(kind==FlowNode::Split){
                if(!depth)return 0;
                --depth;
            }else if(kind==FlowNode::Divider&&!depth)return 1;
        }
        return 0;
    }
    void submit(int param,float value){
        if(!syncing&&change)change(param,value);
    }
    void setup(graph::Button& key,const String& id,const String& title,bool on,int lane){
        key.palette=colours;key.glow=colours.signal[lane];
        key.setComponentID(id);key.setButtonText(title);key.setTitle(title);
        key.setToggleState(on,quiet);
    }
    void knob(int param,const String& key,const String& label,const Pedal::Dial& field,
              float value,int lane=0,bool available=true,const String& tip={}){
        auto& d=knobs[used];
        params[used++]=param;
        d.setComponentID(key);d.setTitle(label);d.setName(label);
        d.setTooltip(tip.isEmpty()?label:tip);
        d.textFromValueFunction=nullptr;
        d.setRange(field.lo,field.hi,field.step);
        d.setDoubleClickReturnValue(true,field.init);
        d.setNumDecimalPlacesToDisplay(field.step>=1?0:field.step<.1f?2:1);
        const String unit(field.unit);
        d.setTextValueSuffix(unit.isEmpty()||unit=="%"||unit==":1"?unit:" "+unit);
        d.bipolar=field.lo==-field.hi;
        d.tint(colours,lane);
        d.setEnabled(available);d.setAlpha(available?1.f:.42f);
        d.setValue(value,quiet);
    }
    static String nativeName(int id){
        switch(id){
            case gain:return uiText("Gain","Гейн");
            case bass:return uiText("Bass","Низ");
            case mid:return uiText("Mid","Середина");
            case treble:return uiText("Treble","Верх");
            case presence:return uiText("Presence","Присутствие");
            case depth:return uiText("Depth","Глубина");
            case master:return uiText("Master","Мастер");
            case tightness:return uiText("Tight","Плотность");
            case sensitivity:return uiText("Sensitivity","Чувствительность");
            case stringNoise:return uiText("String noise","Шум струн");
            case impact:return uiText("Impact","Атака");
            case mic:return uiText("Ribbon blend","Ленточный микрофон");
            case lowCut:return uiText("Low cut","Срез НЧ");
            case highCut:return uiText("High cut","Срез ВЧ");
            case space:return uiText("Room","Комната");
            default:return spec[id].name;
        }
    }
    void native(const Flow& flow,const FlowNode& node){
        const int block=node.block;
        if(block==Route::Amplifier&&node.external){
            message=uiText("The NAM file sets the amp tone. Use EQ to shape it.",
                           "Звучание усилителя задано в файле NAM. Для настройки тембра используй EQ.");
            return;
        }
        const auto& bank=flow.banks[node.slot];
        const auto& values=bank.values;
        if(block==Route::Amplifier&&!singleChannel(bank.head))selector=channel;
        if(block==Route::Cabinet&&!node.external&&!flow.voices[node.slot])selector=cabType;
        if(selector>=0)for(int i=0;i<3;i++)
            setup(choice[i],String(spec[selector].key)+String(i),
                  selector==channel?channels[i]:cabs[i],int(values[selector])==i,side);
        const int guide=pedalGuide::byBlock(block);
        const bool lead=singleChannel(bank.head)||int(values[channel])==2;
        for(int i=0;i<GraphBlocks::parameterCount(block);i++){
            const int id=GraphBlocks::sliderIds[block][i];
            // The IR replaces the speaker and mic, upstream of cuts and room.
            if(node.external&&id==mic)continue;
            auto field=pedalGuide::field(id,spec[id].name);
            if(guide>=0){
                auto name=pedalGuide::controlLabel(pedalGuide::pathModel(block).model.controls[i].label);
                knob(id,spec[id].key,name,field,values[id],side,true,pedalGuide::entries[guide].notes[i].text());
            }else{
                const bool available=id<tightness||lead;
                knob(id,spec[id].key,nativeName(id),field,values[id],side,available,
                     available?String():uiText("Available on Lead","Доступно на канале Lead"));
            }
        }
    }
    void pedal(const Pedal& p){
        const auto& guide=pedalGuide::entries[pedalGuide::byType(p.type)];
        for(int i=0;i<4;i++){
            const auto& field=p.model().controls[i];
            knob(i,"pedal"+String(i),pedalGuide::controlLabel(field.label),field,p.value[i],
                 side,true,guide.notes[i].text());
        }
    }
    void mixer(const Flow& flow,int slot){
        mixing=true;
        const auto& m=flow.mixers[slot];
        knob(0,"blend",uiText("Blend","Баланс"),{"Blend","",0,100,50},
             m.blend,0,m.solo==0,m.solo?uiText("Turn off Solo to blend","Отключи соло для сведения"):
             uiText("Share of path B","Доля ветки B"));
        knobs[0].textFromValueFunction=[](double n){
            const int b=juce::roundToInt(n);
            return String(100-b)+"% A / "+String(b)+"% B";
        };
        for(int i=0;i<2;i++){
            const String path=i?"B":"A";
            knob(2+i,"level"+path,uiText("Level ","Уровень ")+path,{"Level","dB",-36,12,0,.1f},
                 i?m.levelB:m.levelA,i);
            knob(4+i,"pan"+path,uiText("Pan ","Панорама ")+path,{"Pan","",-100,100,0},
                 i?m.panB:m.panA,i);
            knobs[used-1].textFromValueFunction=[](double n){
                return n==0?String("C"):String(n<0?"L ":"R ")+String(std::abs(juce::roundToInt(n)));
            };
            setup(solo[i],"solo"+path,uiText("Solo ","Соло ")+path,m.solo==i+1,i);
            setup(invert[i],"invert"+path,uiText("Invert ","Инверсия ")+path,i?m.invertB:m.invertA,i);
            invert[i].setTooltip(uiText("Reverse polarity of path ","Инвертировать полярность ветки ")+path);
        }
    }
public:
    std::function<void(int,float)> change;
    std::function<void(bool)> gesture;
    FlowInspector(){
        setComponentID("flowInspector");
        for(int i=0;i<11;i++){
            auto& d=knobs[i];
            addChildComponent(d);
            d.onDragStart=[this,i]{
                dragging=i;staleDrag=false;
                if(gesture)gesture(true);
            };
            d.onDragEnd=[this,i]{
                if(dragging!=i)return;
                dragging=-1;staleDrag=false;
                if(gesture)gesture(false);
            };
            d.onValueChange=[this,i]{
                if(i<used&&knobs[i].isEnabled()&&!(dragging==i&&staleDrag))
                    submit(params[i],float(knobs[i].getValue()));
            };
        }
        for(int i=0;i<3;i++){
            addChildComponent(choice[i]);
            choice[i].onClick=[this,i]{if(selector>=0)submit(selector,float(i));};
        }
        for(int i=0;i<2;i++){
            addChildComponent(solo[i]);addChildComponent(invert[i]);
            solo[i].onClick=[this,i]{if(mixing)submit(1,solo[i].getToggleState()?0.f:float(i+1));};
            invert[i].onClick=[this,i]{if(mixing)submit(6+i,invert[i].getToggleState()?0.f:1.f);};
        }
    }
    void update(const Flow& flow,int selected,const graph::Palette& palette,const OnlineTone& tone={},bool missing=false){
        current=tone;
        const juce::ScopedValueSetter<bool> guard(syncing,true);
        colours=palette;
        selector=-1;mixing=false;used=0;message.clear();
        const auto previous=target;
        target={-1};
        if(juce::isPositiveAndBelow(selected,flow.count)){
            const auto& node=flow.nodes[selected];
            side=pathSide(flow,selected);
            target={selected,node.kind,node.slot,node.block,node.pedal.type,node.external};
            if(node.kind==FlowNode::Native)native(flow,node);
            else if(node.kind==FlowNode::PedalFX)pedal(node.pedal);
            else mixer(flow,node.slot);
        }else message=uiText("Select a block to edit its controls","Выбери блок для настройки");
        if(missing)message=uiText("Choose TONE3000 to reconnect or Replace to open a local NAM file.",
                                  "Выбери TONE3000 для повторного входа или «Замена» для открытия файла NAM.");
        // A preset can replace the selected block without changing its index.
        if(dragging>=0&&target!=previous)staleDrag=true;
        for(int i=0;i<11;i++)knobs[i].setVisible(i<used);
        for(auto& c:choice)c.setVisible(selector>=0);
        for(auto& c:solo)c.setVisible(mixing);
        for(auto& c:invert)c.setVisible(mixing);
        resized();repaint();
    }
    void resized()override{
        const float w=float(getWidth()),h=float(getHeight());
        if(w<=0||h<=0)return;
        auto place=[w,h](juce::Component& c,Box r){
            c.setBounds(Box(r.getX()*w/940,r.getY()*h/174,r.getWidth()*w/940,r.getHeight()*h/174).toNearestInt());
        };
        if(mixing){
            for(int i=0;i<2;i++){
                const float x=i?810.f:12.f;
                place(solo[i],{x,40,118,43});place(invert[i],{x,91,118,43});
                const float start=i?568.f:138.f;
                place(knobs[1+2*i],{start,9,115,156});
                place(knobs[2+2*i],{start+119,9,115,156});
            }
            place(knobs[0],{385,9,170,156});
            return;
        }
        const float left=selector==channel?127.f:selector==cabType?196.f:10.f;
        if(selector>=0)for(int i=0;i<3;i++)place(choice[i],{13,16.f+49*i,left-24,44});
        auto row=[&](int first,int n,float y,float height){
            if(!n)return;
            const float width=std::min(208.f,(930-left)/n);
            const float start=(930+left-n*width)*.5f;
            for(int i=0;i<n;i++)place(knobs[first+i],Box(start+i*width,y,width,height).reduced(2,0));
        };
        // Keep the seven tone controls aligned. Articulation uses a second
        // row so all eleven labels remain readable at the smallest size.
        if(used==11){row(0,7,5,80);row(7,4,89,80);}
        else row(0,used,9,156);
    }
    void paint(juce::Graphics& g)override{
        auto bounds=getLocalBounds().toFloat();
        g.setColour(colours.panel);g.fillRoundedRectangle(bounds,8);
        if(mixing){
            auto centre=bounds.withSizeKeepingCentre(bounds.getWidth()*.193f,bounds.getHeight()*.93f);
            g.setColour(colours.dark);g.fillRoundedRectangle(centre,7);
        }
        if(current.pack){
            g.addTransform(juce::AffineTransform::scale(bounds.getWidth()/940.f,bounds.getHeight()/174.f));
            const bool image=current.cover.isValid();
            if(image)g.drawImage(current.cover,Box(16,14,146,146),juce::RectanglePlacement::centred);
            const float left=image?184.f:22.f;
            auto line=[&](float y,const String& text,float sz,bool bold=false){
                graph::label(g,{left,y,920.f-left,30},text,sz,bold?colours.ink:colours.muted,juce::Justification::centredLeft,bold);
            };
            line(13,current.model,23,true);
            line(50,current.title+"    /    @"+current.creator,18);
            line(86,current.includesCab()?toneCabHint(true,false):uiText("Use EQ to shape this model.","Для настройки тембра используй EQ."),17);
            line(124,uiText("Session only. Load this model again when you reopen the project.",
                            "Только на время сессии. При открытии проекта загрузи модель заново."),16);
            return;
        }
        if(message.isNotEmpty())
            graph::label(g,bounds.reduced(15,0),message,bounds.getHeight()*.12f,colours.muted);
    }
};
}
