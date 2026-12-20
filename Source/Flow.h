#pragma once
#include "GraphBlocks.h"
#include "PedalRack.h"

namespace rift {
// A sequence of nodes and balanced [split, upper, divider, lower, mix]
// sections. Each section owns both arms. Empty arms carry dry signal.
struct FlowNode {
    enum Kind { Native, PedalFX, Split, Divider, Mix };
    Kind kind=Native;
    int slot=0,block=0;
    bool enabled=true,external=false;
    Pedal pedal{};
    bool unit()const{return kind==Native||kind==PedalFX;}
};
struct FlowMix {
    float blend=50;
    int solo=0;
    float levelA=0,levelB=0,panA=0,panB=0;
    bool invertA=false,invertB=false;
    bool valid()const{
        return blend>=0&&blend<=100&&solo>=0&&solo<=2&&
          levelA>=-36&&levelA<=12&&levelB>=-36&&levelB<=12&&
          std::abs(panA)<=100&&std::abs(panB)<=100;
    }
};
struct Flow {
    using N=FlowNode;
    static constexpr int maxBanks=4,maxPedals=16,maxSplits=8,maxDepth=4,maxNodes=64;
    bool active=false;
    int count=0;
    std::array<N,maxNodes> nodes{};
    std::array<ParallelState,maxBanks> banks{};
    std::array<FlowMix,maxSplits> mixers{};
    std::array<int,maxBanks> voices{}; // 0 uses cabType, 1..3 select the extended cabinets
    int find(N::Kind kind,int slot,int block=0)const{
        for(int i=0;i<count;i++)if(nodes[i].kind==kind&&nodes[i].slot==slot&&
            (kind!=N::Native||nodes[i].block==block))return i;
        return -1;
    }
    bool hasSplit()const{
        for(int i=0;i<count;i++)if(nodes[i].kind==N::Split)return true;
        return false;
    }
    int freeSlot(N::Kind k,int block=0)const{
        const int cap=k==N::PedalFX?maxPedals:k==N::Native?maxBanks:maxSplits;
        for(int i=0;i<cap;i++)if(find(k,i,block)<0)return i;
        return -1;
    }
    bool valid()const{
        if(count<0||count>maxNodes||(!active&&count))return false;
        int stack[maxDepth]{},depth=0,seen=0,middle=0;
        bool units[maxBanks][12]{},fx[maxPedals]{};
        for(int v:voices)if(v<0||v>3)return false;
        for(auto& bank:banks){
            if(bank.head<0||bank.head>=headCount)return false;
            for(int j=0;j<rift::count;j++){
                float v=bank.values[j];
                if(!(v>=spec[j].lo&&v<=spec[j].hi)||(spec[j].step==1&&std::floor(v)!=v))return false;
            }
        }
        for(int i=0;i<count;i++){
            const auto& n=nodes[i];
            const int s=n.slot;
            if(s<0)return false;
            if(n.kind==N::Native){
                if(s>=maxBanks||n.block<0||n.block>=12||units[s][n.block])return false;
                if(n.external&&n.block!=Route::Amplifier&&n.block!=Route::Cabinet)return false;
                units[s][n.block]=true;
            }else if(n.kind==N::PedalFX){
                if(s>=maxPedals||fx[s]||n.pedal.type<0||n.pedal.type>=Pedal::types)return false;
                fx[s]=true;
                for(int j=0;j<4;j++){
                    const auto& d=n.pedal.model().controls[j];
                    if(!(n.pedal.value[j]>=d.lo&&n.pedal.value[j]<=d.hi))return false;
                }
            }else{
                if(s>=maxSplits||!mixers[s].valid())return false;
                if(n.kind==N::Split){
                    if(depth==maxDepth||(seen&(1<<s)))return false;
                    seen|=1<<s;stack[depth++]=s;
                }else if(!depth||s!=stack[depth-1])return false;
                else if(n.kind==N::Divider){
                    if(middle&(1<<s))return false;
                    middle|=1<<s;
                }else if(n.kind==N::Mix&&(middle&(1<<s)))--depth;
                else return false;
            }
        }
        return !depth;
    }
    bool insert(int gap,N node){
        if(count>=maxNodes||gap<0||gap>count)return false;
        std::move_backward(nodes.begin()+gap,nodes.begin()+count,nodes.begin()+count+1);
        nodes[gap]=node;++count;
        return true;
    }
    void erase(int i,int length=1){
        if(i<0||length<=0||i>count-length)return;
        std::move(nodes.begin()+i+length,nodes.begin()+count,nodes.begin()+i);
        count-=length;
    }
    bool split(int from,int end){
        const int slot=freeSlot(N::Split);
        if(slot<0||count>maxNodes-3||from<0||from>end||end>count)return false;
        auto next=*this;
        next.mixers[slot]={};
        next.insert(end,{N::Mix,slot});next.insert(end,{N::Divider,slot});next.insert(from,{N::Split,slot});
        if(!next.valid())return false;
        *this=next;return true;
    }
    // Keep both arms in series (0), or explicitly retain just the top (1) or bottom (2).
    bool join(int slot,int keep=0){
        int a=find(N::Split,slot),b=find(N::Divider,slot),c=find(N::Mix,slot);
        if(a<0||b<=a||c<=b)return false;
        if(keep==1)erase(b,c-b+1);
        else{erase(c);erase(b);}
        erase(a,keep==2?b-a:1);
        return true;
    }
    int move(int i,int gap){
        if(i<0||i>=count||gap<0||gap>count||gap==i||gap==i+1||nodes[i].kind==N::Divider)return -1;
        auto next=*this;
        next.erase(i);
        const int to=gap-int(gap>i);
        next.insert(to,nodes[i]);
        if(!next.valid())return -1;
        *this=next;return to;
    }
    bool canMove(int i,int gap)const{auto copy=*this;return copy.move(i,gap)>=0;}
    bool addPedal(int gap,Pedal p){
        int s=freeSlot(N::PedalFX);if(s<0)return false;
        p.id=s;
        return insert(gap,{N::PedalFX,s,0,p.enabled,false,p});
    }
    bool addBlock(int gap,int id,int model=0,int copy=-1){
        if(model< -1||(model<0&&id!=Route::Amplifier&&id!=Route::Cabinet)||
           (id==Route::Cabinet&&model>5)||(id==Route::Amplifier&&model>=headCount))return false;
        int slot=freeSlot(N::Native,id);
        if(slot<0||id<0||id>=12||copy>=maxBanks||!insert(gap,{N::Native,slot,id,true,model<0}))return false;
        auto& dst=banks[slot];
        const auto& src=banks[copy>=0?copy:0];
        for(int k=0;k<GraphBlocks::parameterCount(id);k++){
            int param=GraphBlocks::sliderIds[id][k];
            dst.values[param]=src.values[param];
        }
        if(id==Route::Amplifier){
            dst.head=copy>=0||model<0?src.head:model;dst.values[channel]=src.values[channel];
        }
        if(id==Route::Cabinet){
            voices[slot]=copy>=0?voices[copy]:std::max(0,model-2);
            dst.values[cabType]=copy>=0||model<0?src.values[cabType]:float(std::min(2,model));
        }
        return true;
    }
    bool duplicate(int i){
        if(i<0||i>=count||!nodes[i].unit())return false;
        auto n=nodes[i];
        if(n.kind==N::PedalFX)return addPedal(i+1,n.pedal);
        if(!addBlock(i+1,n.block,n.external?-1:0,n.slot))return false;
        nodes[i+1].enabled=n.enabled;return true;
    }
    // Convert only on the first edit. Until then old patches use the exact
    // original processor, including their oversampling and output limiting.
    static Flow fromLegacy(ParallelState a,ParallelState b,const PedalBoard& board,bool nam,bool ir){
        Flow f;f.active=true;
        const bool dual=a.route.advanced&&b.on;
        if(!a.route.advanced)a.route={};
        f.banks[0]=a;f.banks[1]=b;
        auto lane=[&](int s){
            auto& v=f.banks[s];
            for(int id:v.route.order)if(v.active(id))
                f.insert(f.count,{N::Native,s,id,true,!s&&((id==Route::Amplifier&&nam)||(id==Route::Cabinet&&ir))});
        };
        for(int i=0;i<board.split;i++)f.addPedal(f.count,board.slots[i]);
        if(dual)f.insert(f.count,{N::Split,0});
        lane(0);
        if(dual){
            f.insert(f.count,{N::Divider,0});lane(1);f.insert(f.count,{N::Mix,0});
            f.mixers[0]={b.blend,b.solo,0,0,b.panA,b.panB,false,b.invert};
        }
        for(int i=board.split;i<board.count;i++)f.addPedal(f.count,board.slots[i]);
        return f;
    }
};
}
