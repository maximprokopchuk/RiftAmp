#pragma once
#include "Navigation.h"
#include "FlowCanvas.h"

namespace rift {
// The main panel already has seven fixed stompboxes. Show every other
// pedal (including additional native instances) in signal order. Never
// substitute the first instance just because the model name matches.
class ChainExtras final:public Component {
    using N=FlowNode;
    struct Item {
        int node,slot,block;
        N::Kind kind;
        String label;
        bool on;
        bool matches(const FlowNode& n)const{
            return n.kind==kind&&n.slot==slot&&block==(kind==N::PedalFX?int(n.pedal.type):n.block);
        }
    };
    static constexpr int pageSize=4;
    NavKey names[pageSize],switches[pageSize],prev{"previous",NavKey::Arrow},next{"next",NavKey::Arrow};
    std::vector<Item> items;
    Processor& proc;
    int offset=0;
    int board=-1,mask=-1;
    unsigned graph=0,generation=0;
    bool ru=false;
    void display(){
        for(int i=0;i<pageSize;++i){
            auto& key=names[i];auto& sw=switches[i];
            const bool show=offset+i<int(items.size());
            key.setVisible(show);sw.setVisible(show);
            if(!show)continue;
            const auto& item=items[size_t(offset+i)];
            key.setButtonText(item.label+String::fromUTF8("  ›"));
            key.setTooltip(uiText("Edit in Chain","Настроить в цепи")+String::fromUTF8(" · ")+item.label);
            sw.setButtonText(item.on?uiText("On","Вкл"):uiText("Off","Выкл"));
            sw.setToggleState(item.on,dontSendNotification);
            sw.setTitle(item.label+String::fromUTF8(" · ")+sw.getButtonText());
        }
        prev.setVisible(items.size()>pageSize);next.setVisible(items.size()>pageSize);
        prev.setEnabled(offset>0);next.setEnabled(offset+pageSize<int(items.size()));
        resized();repaint();
    }
    void action(int i,bool toggle){
        if(!isPositiveAndBelow(offset+i,int(items.size())))return;
        const auto item=items[size_t(offset+i)];
        if(sync()||!isPositiveAndBelow(offset+i,int(items.size())))return;
        auto f=proc.flowSnapshot();
        if(!isPositiveAndBelow(item.node,f.count)||!item.matches(f.nodes[item.node]))return;
        if(!toggle){edit(item.node);return;}
        if(!proc.matrix.active()&&item.kind==N::PedalFX){
            // Preserve the legacy engine until the user actually edits routing.
            auto rack=proc.pedals.board();
            if(item.slot>=rack.count||rack.slots[item.slot].type!=item.block)return;
            rack.slots[item.slot].enabled=!item.on;
            if(proc.pedals.set(rack))proc.dirty();
        }else{
            auto& node=f.nodes[item.node];
            node.enabled=node.pedal.enabled=!item.on;
            proc.applyFlow(f);
        }
        sync();
    }
public:
    std::function<void(int)> edit;
    explicit ChainExtras(Processor& p):proc(p){
        setComponentID("chainExtras");
        for(int i=0;i<pageSize;++i){
            auto& n=names[i];auto& s=switches[i];
            n.face=NavKey::Link;s.face=NavKey::Switch;
            n.setComponentID("name"+String(i));s.setComponentID("power"+String(i));
            n.onClick=[this,i]{action(i,false);};s.onClick=[this,i]{action(i,true);};
            addChildComponent(n);addChildComponent(s);
        }
        next.index=1;prev.index=0;
        prev.onClick=[this]{offset-=pageSize;display();};
        next.onClick=[this]{offset+=pageSize;display();};
        addChildComponent(prev);addChildComponent(next);
    }
    bool sync(){
        auto stamp=proc.matrix.revision.load(),id=proc.library.generation.load();
        const int version=proc.pedals.revision();
        const bool legacy=!proc.matrix.active();
        // Native switches change the item indexes in the compact legacy view.
        int bits=0;
        if(legacy){
            for(int i=0;i<12;i++)if(proc.enabledBlock(i))bits|=1<<i;
            if(proc.route().advanced&&proc.parallel.enabled())bits|=1<<12;
        }
        if(mask==bits&&graph==stamp&&board==version&&generation==id&&ru==uiRussian())return false;
        if(id!=generation)offset=0;
        mask=bits;graph=stamp;board=version;generation=id;ru=uiRussian();
        items.clear();
        const auto f=proc.flowSnapshot();
        for(int i=0;i<f.count;++i){
            const auto& n=f.nodes[i];
            if(n.kind!=N::PedalFX&&!(n.kind==N::Native&&n.slot>0&&
               (n.block<Route::Amplifier||n.block>Route::Equalizer)))continue;
            auto label=FlowCanvas::title(n,f);
            if(n.kind==N::PedalFX){
                if(n.pedal.type==Pedal::Tape)label=uiText("Tape delay","Лента · дилей");
                else if(n.pedal.type>=Pedal::PingPong&&n.pedal.type<=Pedal::Ducking)
                    label+=uiText(" delay"," · дилей");
            }else label+=" "+String(n.slot+1);
            items.push_back({i,n.slot,n.kind==N::PedalFX?int(n.pedal.type):n.block,n.kind,label,n.enabled});
        }
        if(offset>=int(items.size()))offset=0;
        display();return true;
    }
    bool empty()const{return items.empty();}
    int active()const{return int(std::count_if(items.begin(),items.end(),[](auto& e){return e.on;}));}
    void applyTheme(const Theme& theme){
        for(auto& n:names)n.applyTheme(theme);
        for(auto& s:switches)s.applyTheme(theme);
        prev.applyTheme(theme);next.applyTheme(theme);
    }
    void resized()override{
        auto row=getLocalBounds();
        const int h=row.getHeight(),margin=jmax(1,h/16);
        if(items.size()>pageSize){
            prev.setBounds(row.removeFromLeft(h));next.setBounds(row.removeFromRight(h));
        }
        const int width=row.getWidth()/pageSize;
        for(int i=0;i<pageSize;i++){
            auto cell=row.removeFromLeft(width).reduced(margin,0);
            switches[i].setBounds(cell.removeFromLeft(roundToInt(h*1.63f)));
            names[i].setBounds(cell.withTrimmedLeft(margin));
        }
    }
};
}
