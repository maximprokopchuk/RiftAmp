#pragma once
#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>

namespace lead_test {
using namespace rift;

// Spot-check the actual engine path separately from measuring preamp gain.
inline void checkControl(ID control){
    static_assert(numPresets>=9);
    for(int p=0;p<8;++p){
        assert(preset(p)[control]==5.f);
        assert(preset(p)[impact]==0.f);
    }
    const auto ironclad=preset(8);
    assert(ironclad[tightness]==8.6f && ironclad[sensitivity]==7.5f);
    assert(ironclad[stringNoise]==6.6f && ironclad[impact]==5.f);
    auto render=[&](int model,float amount,bool active){
        auto v=preset(0);
        v[channel]=float(model);v[control]=amount;v[power]=active?1.f:0.f;
        std::array<float,4096> x{};
        for(int i=0;i<int(x.size());++i)
            x[i]=.024f*std::sin(.01f*i)+.007f*std::sin(.087f*i)+.009f*std::cos(.64f*i);
        Engine amp; amp.prepare(48000);
        amp.process(x.data(),nullptr,int(x.size()),v);
        for(auto sample:x)assert(std::isfinite(sample)&&std::abs(sample)<.98f);
        return x;
    };
    for(int model:{0,1})assert(render(model,0,true)==render(model,10,true));
    assert(render(2,0,false)==render(2,10,false));
    assert(render(2,0,true)!=render(2,10,true));
}

// Measure the steady-state level after the transient has decayed.
template<class Source>
double measure(int sr,ID control,float amount,Source signal,bool post=false){
    auto v=preset(0);v[control]=amount;
    LeadInput front;front.prepare(float(sr));
    double energy=0;
    for(int n=0;n<sr/4;++n){
        const float x=front.shape(signal(float(n)/sr),v);
        const float y=post?front.recover(x):x;
        if(n>=sr/8)energy+=double(y)*y;
    }
    assert(std::isfinite(energy)&&energy>0);
    return 10*std::log10(energy/(sr/4-sr/8));
}
}
