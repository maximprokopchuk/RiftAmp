#pragma once
#include <cmath>

namespace rift::monitoring {
inline constexpr int initialBuffer=128;

// Select an advertised size close to 1.33 ms without pushing a driver
// below 64 frames at standard rates. Smaller sizes remain available manually.
template <typename Sizes>
int quickBuffer(const Sizes& available,double rate,int current){
    if(!(rate>0)||!std::isfinite(rate)||current<=0)return 0;
    int best=0;
    for(int frames:available){
        if(frames<64||frames*750.0<rate||frames>=current)continue;
        if(!best||frames<best)best=frames;
    }
    return best;
}

// Core Audio and WASAPI already include the I/O buffers. JUCE also accounts
// for the extra buffer when combining two separate Core Audio devices.
inline double deviceMilliseconds(double rate,int inputSamples,int outputSamples){
    if(!(rate>0)||!std::isfinite(rate)||inputSamples<=0||outputSamples<=0)return 0;
    return (double(inputSamples)+outputSamples)*1000.0/rate;
}
}
