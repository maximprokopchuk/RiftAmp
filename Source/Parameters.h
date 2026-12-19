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
inline constexpr const char* presets[]={"Tectonic Rhythm","Tidal Force","Obsidian Lead","Glass Shoals","Ash & Iron","Low Tide","Orbital Fuzz","Polar Lights","Ironclad",
    "Grid Divide","Cinder Fall","Glass Current","Afterimage","Ivory Tower",
    "Live Wire","Steel Mill","Red Cabinet","Blue Hour","Night Train",
    "Rift Valley","Ashen Wake","Heavy Water","Frost Choir","Sunken Bell",
    "Fault Line","Piston","Black Alloy","Cut Glass","Velocity",
    "Master Cut","Atlas","Silk Road","Warm Circuit","Last Light",
    "Dead Stop","Recoil"};
inline constexpr int numPresets=int(sizeof(presets)/sizeof(*presets));
inline constexpr float eqFreq[9]={65,125,250,500,1000,2000,4000,8000,12000};
inline constexpr const char* channels[]={"Clean","Crunch","Lead"};
inline constexpr const char* cabs[]={"4x12 Modern","4x12 Vintage","2x12 Open"};
inline constexpr const char* genres[]={
    "Modern metal","Metalcore","Lead","Clean","Hard rock","Drop tuning","Fuzz","Ambient","Djent",
    "Djent","Metalcore","Clean","Ambient","Lead",
    "Hard rock","Thrash","Classic rock","Blues","Lead",
    "Alternative metal","Death metal","Doom","Black metal","Ambient",
    "Metalcore","Djent","Death metal","Thrash","Lead",
    "Thrash","Progressive","Lead","Fusion","Clean",
    "Djent","Thrash"
};
static_assert(sizeof(genres)/sizeof(*genres)==numPresets);
inline constexpr int presetHead(int i){return i>=9&&i<numPresets?(i-9)/5:0;}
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
      case 9: // Grid Divide
        v=preset(8);v[gain]=6.1f;v[tightness]=9.4f;v[impact]=7.3f;v[depth]=6.2f;
        v[mid]=5.7f;v[gate]=-54;v[highCut]=7900;v[band1]=1.8f;break;
      case 10: // Cinder Fall
        v=preset(8);v[gain]=7.2f;v[tightness]=7.2f;v[mid]=6.2f;v[impact]=6;
        v[cabType]=1;v[mic]=4.7f;v[lowCut]=77;break;
      case 11: // Glass Current
        v=preset(3);v[chorusMix]=2.4f;v[delay]=1;v[delayMix]=2.2f;v[timeMs]=268;
        v[bass]=5.9f;v[mic]=6.5f;v[treble]=5.1f;break;
      case 12: // Afterimage
        v=preset(7);v[phaseMix]=1.7f;v[phaser]=1;v[timeMs]=628;v[feedback]=5.2f;
        v[delayMix]=4;v[highCut]=9600;v[space]=4;break;
      case 13: // Ivory Tower
        v=preset(2);v[gain]=6.6f;v[mid]=6.9f;v[delayMix]=2.9f;v[timeMs]=422;
        v[sensitivity]=8.5f;v[tightness]=6.4f;v[gate]=-71;break;
      case 14: // Live Wire
        v=preset(4);v[gain]=7.4f;v[bass]=6.2f;v[mid]=5.2f;v[treble]=5.3f;
        v[depth]=6.5f;v[mic]=4.2f;v[master]=6.7f;break;
      case 15: // Steel Mill
        v=preset(8);v[gain]=6.9f;v[mic]=3.8f;v[depth]=6.8f;v[mid]=3.7f;
        v[tightness]=8;v[impact]=6.7f;v[cabType]=1;v[band1]=3;break;
      case 16: // Red Cabinet
        v=preset(4);v[gain]=5.8f;v[bass]=6.8f;v[mid]=5.1f;v[treble]=5.9f;
        v[space]=3.4f;v[reverb]=1;v[decay]=1.4f;v[verbMix]=1.4f;break;
      case 17: // Blue Hour
        v=preset(4);v[gain]=4.2f;v[bass]=5.8f;v[mid]=6.1f;v[mic]=5.4f;
        v[presence]=4.1f;v[treble]=4.3f;v[reverb]=1;v[verbMix]=2.7f;v[decay]=2.7f;v[gate]=-73;break;
      case 18: // Night Train
        v=preset(2);v[boost]=0;v[cabType]=1;v[gain]=7.2f;v[mid]=5.8f;
        v[presence]=5;v[bass]=6.3f;v[timeMs]=314;v[delayMix]=2.8f;break;
      case 19: // Rift Valley
        v=preset(1);v[gain]=6.2f;v[tightness]=6.8f;v[impact]=4.6f;v[mic]=4.7f;
        v[mid]=5;v[bass]=4.7f;v[depth]=5.7f;break;
      case 20: // Ashen Wake
        v=preset(8);v[gain]=7.5f;v[tightness]=9;v[impact]=6.8f;v[mid]=5;
        v[bass]=4;v[depth]=4;v[mic]=2.3f;v[lowCut]=75;break;
      case 21: // Heavy Water
        v=preset(4);v[boost]=1;v[fuzz]=1;v[fuzzAmount]=4.7f;v[fuzzTone]=3.6f;
        v[gain]=5.7f;v[mic]=6.1f;v[highCut]=5800;v[depth]=6.3f;v[bass]=5.4f;v[output]=-9;break;
      case 22: // Frost Choir
        v=preset(2);v[gain]=7.5f;v[reverb]=1;v[verbMix]=3;v[decay]=3.8f;
        v[delay]=0;v[treble]=6.8f;v[bass]=3.1f;v[mid]=5.7f;v[depth]=3.7f;v[tightness]=7.9f;v[lowCut]=96;break;
      case 23: // Sunken Bell
        v=preset(7);v[oct]=1;v[octaveMix]=1.5f;v[chorusMix]=2.2f;v[treble]=6.3f;
        v[cabType]=0;v[timeMs]=552;v[decay]=7.8f;v[mic]=4.9f;break;
      case 24: // Fault Line
        v=preset(8);v[gain]=6.3f;v[bass]=5.4f;v[mid]=5.2f;v[depth]=6.4f;
        v[impact]=6.1f;v[mic]=4.7f;v[lowCut]=69;v[highCut]=8250;break;
      case 25: // Piston
        v=preset(8);v[gain]=5.8f;v[tightness]=9.1f;v[sensitivity]=7.4f;v[impact]=7.8f;
        v[bass]=5.5f;v[mid]=4.9f;v[gate]=-55;v[band2]=-1.3f;v[depth]=6.5f;break;
      case 26: // Black Alloy
        v=preset(0);v[gain]=7.1f;v[bass]=5.3f;v[mid]=4.4f;v[tightness]=8.1f;
        v[sensitivity]=6.9f;v[impact]=5.5f;v[depth]=6.9f;v[gate]=-56;v[highCut]=7450;break;
      case 27: // Cut Glass
        v=preset(1);v[gain]=6;v[bass]=5.4f;v[mid]=4;v[tightness]=7.6f;
        v[impact]=6.2f;v[mic]=3.4f;v[cabType]=0;v[presence]=6.1f;break;
      case 28: // Velocity
        v=preset(2);v[gain]=6.8f;v[mid]=5.9f;v[sensitivity]=9;v[tightness]=6.4f;
        v[stringNoise]=6;v[impact]=2.5f;v[timeMs]=289;v[feedback]=2.8f;v[depth]=5.6f;break;
      case 29: // Master Cut
        v=preset(8);v[gain]=6.8f;v[bass]=2.4f;v[mid]=6.4f;v[treble]=6.7f;
        v[depth]=5.9f;v[impact]=6.1f;v[mic]=3.8f;v[cabType]=1;break;
      case 30: // Atlas
        v=preset(8);v[gain]=6.2f;v[bass]=3.3f;v[mid]=6.5f;v[treble]=5.9f;
        v[depth]=5;v[tightness]=7.4f;v[sensitivity]=8.5f;v[impact]=4.5f;v[band4]=1.5f;break;
      case 31: // Silk Road
        v=preset(2);v[gain]=7.4f;v[bass]=3.6f;v[treble]=6.5f;v[mid]=6.9f;
        v[sensitivity]=8.7f;v[mic]=5.2f;v[timeMs]=398;v[verbMix]=2.9f;break;
      case 32: // Warm Circuit
        v=preset(4);v[gain]=4.8f;v[bass]=4.6f;v[mid]=7.1f;v[treble]=5.1f;
        v[cabType]=2;v[mic]=5.7f;v[reverb]=1;v[decay]=2.5f;v[verbMix]=1.8f;v[gate]=-68;break;
      case 33: // Last Light
        v=preset(3);v[gain]=5.5f;v[bass]=5.8f;v[mid]=6.8f;v[treble]=4.6f;
        v[presence]=4.8f;v[delay]=1;v[timeMs]=366;v[delayMix]=1.7f;v[chorusMix]=2.3f;break;
      case 34: // Dead Stop
        v=preset(8);v[space]=0;v[gain]=5.8f;v[bass]=4.6f;v[depth]=5.3f;v[mid]=5.2f;
        v[impact]=8.4f;v[tightness]=10;v[treble]=5.2f;v[presence]=5.2f;v[mic]=4;break;
      case 35: // Recoil
        v=preset(0);v[space]=0;v[drive]=.6f;v[level]=7.7f;v[gain]=6.2f;v[bass]=5.2f;
        v[depth]=5.9f;v[mid]=5.9f;v[sensitivity]=7;v[stringNoise]=6;v[impact]=3;
        v[tightness]=7;v[mic]=3.5f;v[lowCut]=65;break;
    }
    return v;
}
}
