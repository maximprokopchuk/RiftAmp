#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rift {
enum ID {
    input, gate, transpose, output, channel, gain, bass, mid, treble, presence, depth, master,
    oct, octaveMix, fuzz, fuzzAmount, fuzzTone, boost, drive, tone, level, phaser, phaseSpeed, phaseMix,
    cabinet, cabType, mic, lowCut, highCut, space,
    eq, band0, band1, band2, band3, band4, band5, band6, band7, band8,
    chorus, chorusRate, chorusMix, delay, timeMs, feedback, delayMix, reverb, decay, damp, verbMix,
    power, tightness, sensitivity, stringNoise, impact, count
};
struct Spec {const char* key; const char* name; float lo,hi,def,step; const char* unit;};
#define SWITCH(key,label,def) {#key,label,0,1,def,1,""}
#define KNOB(key,label,def) {#key,label,0,10,def,0.01f,""}
#define BAND(key,label) {#key,label,-12,12,0,0.1f,"dB"}
inline constexpr Spec spec[] = {
    {"input","Input",-24,24,0,.1f,"dB"},{"gate","Gate",-90,-20,-58,1,"dB"},
    {"transpose","Transpose",-12,12,0,1,"st"},{"output","Output",-36,12,-6,.1f,"dB"},
    {"channel","Channel",0,2,2,1,""},
    KNOB(gain,"Gain",6.4f),KNOB(bass,"Bass",4.1f),KNOB(mid,"Mid",5.8f),KNOB(treble,"Treble",5.6f),
    KNOB(presence,"Presence",5.9f),KNOB(depth,"Depth",4.7f),KNOB(master,"Master",6.1f),
    SWITCH(oct,"Octave",0),KNOB(octaveMix,"Octave mix",3.3f),
    SWITCH(fuzz,"Fuzz",0),KNOB(fuzzAmount,"Fuzz gain",5),KNOB(fuzzTone,"Fuzz tone",4.3f),
    SWITCH(boost,"Overdrive",1),KNOB(drive,"Drive",1.3f),KNOB(tone,"Boost tone",5),KNOB(level,"Boost level",7.5f),
    SWITCH(phaser,"Phaser",0),{"phaseSpeed","Phaser rate",.05f,4,.43f,.01f,"Hz"},KNOB(phaseMix,"Phaser mix",5),
    SWITCH(cabinet,"Cabinet",1),{"cabType","Cabinet model",0,2,0,1,""},
    KNOB(mic,"Ribbon blend",3.2f),{"lowCut","Cab low cut",30,220,72,1,"Hz"},
    {"highCut","Cab high cut",2500,14000,8500,10,"Hz"},KNOB(space,"Room",1),
    SWITCH(eq,"Graphic EQ",1),
    BAND(e65,"65 Hz"),BAND(e125,"125 Hz"),BAND(e250,"250 Hz"),BAND(e500,"500 Hz"),
    BAND(e1k,"1 kHz"),BAND(e2k,"2 kHz"),BAND(e4k,"4 kHz"),BAND(e8k,"8 kHz"),BAND(e12k,"12 kHz"),
    SWITCH(chorus,"Chorus",0),{"chorusRate","Chorus rate",.05f,5,.65f,.01f,"Hz"},KNOB(chorusMix,"Chorus mix",3.6f),
    SWITCH(delay,"Delay",0),{"timeMs","Delay time",30,1200,365,1,"ms"},KNOB(feedback,"Feedback",4),
    KNOB(delayMix,"Delay mix",2.4f),SWITCH(reverb,"Reverb",0),{"decay","Decay",.3f,9,2.4f,.1f,"s"},
    KNOB(damp,"Damping",5),KNOB(verbMix,"Reverb mix",2),
    SWITCH(power,"Power",1),
    {"tightness","Tight",0,10,5,.1f,""},
    {"sensitivity","Sensitivity",0,10,5,.1f,""},
    {"stringNoise","String Noise",0,10,5,.1f,""},
    {"impact","Impact",0,10,0,.1f,""}
};
#undef SWITCH
#undef KNOB
#undef BAND
static_assert(sizeof(spec)/sizeof(Spec)==count);
using Values=std::array<float,count>;
inline constexpr const char* presets[]={"Tectonic Rhythm","Tidal Force","Obsidian Lead","Glass Shoals","Ash & Iron","Low Tide","Orbital Fuzz","Polar Lights","Ironclad"};
inline constexpr int numPresets=int(sizeof(presets)/sizeof(*presets));
inline constexpr float eqFreq[9]={65,125,250,500,1000,2000,4000,8000,12000};
inline constexpr const char* channels[]={"Clean","Crunch","Lead"};
inline constexpr const char* cabs[]={"4x12 Modern","4x12 Vintage","2x12 Open"};
inline Values preset(int i){
    Values v{};
    for(int k=0;k<count;++k)v[k]=spec[k].def;
    switch(i){
      case 0:v[band2]=-1.4f;v[band5]=1.1f;v[band7]=-1.8f;break;
      case 1:v[cabType]=1;v[depth]=6;v[gain]=7.1f;v[treble]=6;v[mid]=4;v[band1]=1;v[band4]=-1.5f;v[gate]=-53;break;
      case 2:v[delay]=v[reverb]=1;v[delayMix]=2.4f;v[verbMix]=2.3f;v[mid]=7.3f;v[gain]=7.4f;v[mic]=4.6f;v[gate]=-68;break;
      case 3:v[channel]=0;v[cabType]=2;v[boost]=0;v[gate]=-79;v[chorus]=v[reverb]=1;v[verbMix]=3.4f;v[decay]=4;v[treble]=6.4f;v[presence]=6;v[master]=7.8f;v[gain]=4;v[space]=3;break;
      case 4:v[channel]=1;v[cabType]=1;v[boost]=0;v[gain]=6.2f;v[mid]=6;v[bass]=5.6f;v[space]=2.7f;v[gate]=-65;break;
      case 5:v[transpose]=-2;v[depth]=5.3f;v[gate]=-52;v[lowCut]=56;v[drive]=.6f;v[gain]=5.4f;v[mic]=2;v[band2]=-2;break;
      case 6:v[channel]=1;v[cabType]=1;v[boost]=0;v[fuzz]=v[oct]=v[phaser]=1;v[gain]=4.3f;v[fuzzAmount]=6.8f;v[octaveMix]=4;v[depth]=6;v[phaseSpeed]=.28f;v[gate]=-62;break;
      case 7:v[channel]=0;v[boost]=0;v[gate]=-80;v[cabType]=2;v[chorus]=v[delay]=v[reverb]=1;v[delayMix]=3.6f;v[timeMs]=495;v[feedback]=6.8f;v[decay]=6.5f;v[verbMix]=4.7f;v[master]=7;v[gain]=5;v[chorusRate]=.22f;v[highCut]=10900;break;
      case 8:
        v[tightness]=8.6f;v[sensitivity]=7.5f;v[stringNoise]=6.6f;v[impact]=5;
        v[gain]=6.8f;v[drive]=.85f;v[level]=8;v[tone]=5.6f;
        v[bass]=4.6f;v[mid]=5.3f;v[treble]=5.9f;v[depth]=5.5f;v[presence]=5.4f;
        v[lowCut]=65;v[highCut]=8250;v[space]=.2f;
        v[band1]=2.4f;v[band2]=-2.8f;v[band3]=-1;v[band5]=2;v[band7]=-2.2f;break;
    }
    return v;
}
}
