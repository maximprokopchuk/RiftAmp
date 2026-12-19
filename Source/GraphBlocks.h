#pragma once
#include "ParallelRig.h"

namespace rift {
// Keep the graph and the single-lane editor on the same parameter map.
struct GraphBlocks {
    static constexpr const char* shortNames[]={"Gate","Pitch","Octave","Phase","Fuzz","Drive","Amp","Cab","EQ","Chorus","Delay","Verb"};
    static constexpr const char* names[]={"Gate","Transpose","Octave","Phaser","Fuzz","Overdrive","Amplifier","Cabinet","Graphic EQ","Chorus","Delay","Reverb"};
    static constexpr int sliderIds[][11]={
        {gate,-1},{transpose,-1},{octaveMix,-1},{phaseSpeed,phaseMix,-1},
        {fuzzAmount,fuzzTone,-1},{drive,tone,level,-1},
        {gain,bass,mid,treble,presence,depth,master,tightness,sensitivity,stringNoise,impact},
        {mic,lowCut,highCut,space,-1},{band0,band1,band2,band3,band4,band5,band6,band7,band8,-1},
        {chorusRate,chorusMix,-1},{timeMs,feedback,delayMix,-1},{decay,damp,verbMix,-1}
    };

    static int parameterCount(int block)noexcept{
        int n=0;
        while(n<11&&sliderIds[block][n]>=0)++n;
        return n;
    }
    static int position(const Route& route,int id)noexcept{
        const auto& order=route.order;
        return int(std::find(order.begin(),order.end(),id)-order.begin());
    }
    // Both lanes have one instance of each effect. A drop into the other
    // lane replaces its matching effect and moves it to the indicated slot.
    static void copyBlock(const ParallelState& src,ParallelState& dst,int id,int slot){
        if(id<0||id>=12||slot<0||slot>=12)return;
        for(int i=0;i<parameterCount(id);i++){
            int param=sliderIds[id][i];
            dst.values[param]=src.values[param];
        }
        if(id==Route::Amplifier){dst.head=src.head;dst.values[channel]=src.values[channel];}
        if(id==Route::Cabinet)dst.values[cabType]=src.values[cabType];
        if(src.active(id)!=dst.active(id))dst.toggle(id);
        dst.route.move(position(dst.route,id),slot);
    }
};
}
