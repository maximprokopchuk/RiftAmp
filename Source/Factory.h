#pragma once
#include "AmpHeads.h"

namespace rift::factory {
// The former 36 programme numbers remain valid in session files and set lists.
// Only the curated bank is enumerated in the plug-in, library and MIDI controls.
struct Tone {const char* name;const char* genre;Head head;};
inline constexpr Tone bank[]={
    {"Pressure","Heavy riff / palm mute",Head::Strike},
    {"Clear Water","Clean / dry",Head::Rift},
    {"Dotted Lights","Clean / dotted delay",Head::Crown},
    {"Slow Tide","Ambient / chorus",Head::Rift},
    {"Open Road","Edge of breakup",Head::Crown},
    {"Hot Wire","Rock crunch",Head::Crown},
    {"Wide Awake","Heavy chords",Head::Caldera},
    {"Fast Lane","Thrash rhythm",Head::Forge},
    {"Liquid Lead","Solo / legato / delay",Head::Forge},
    {"Orbit","Octave fuzz",Head::Rift}
};
inline constexpr int size=int(std::size(bank));
inline constexpr int first=numPresets;
inline constexpr int end=first+size;
inline constexpr int head(int p){return int(bank[p].head);}
inline constexpr int storedHead(int id){return id<first?presetHead(id):head(id-first);}
inline constexpr const char* name(int id){return id<first?presets[id]:bank[id-first].name;}
inline Values tone(int p){
    Values v{};
    for(int i=0;i<rift::count;i++)v[i]=spec[i].def;
    v[space]=0;v[stringNoise]=1.5f;v[boost]=0;v[output]=-13;
    switch(p){
        case 0:
            v[output]=-14.5f;
            v[gain]=9;v[bass]=3.2f;v[mid]=5.6f;v[treble]=4.3f;v[presence]=4.4f;
            v[boost]=1;v[drive]=2;v[rift::tone]=3.7f;v[level]=8.5f;
            v[tightness]=6.5f;v[sensitivity]=5.7f;v[mic]=3.9f;
            v[lowCut]=92;v[highCut]=9050;v[band2]=2.4f;v[band3]=.8f;v[band5]=1;v[band7]=1.7f;
            break;
        case 1:
            v[output]=-11.5f;
            v[channel]=0;v[gain]=2.1f;v[cabType]=2;v[master]=6.6f;v[depth]=3.3f;
            v[treble]=6.2f;v[mic]=4;v[band1]=-1.5f;v[band5]=1.5f;
            break;
        case 2:
            v[output]=-10.5f;v[band3]=-2.5f;v[band6]=2;
            v[channel]=0;v[gain]=3.6f;v[cabType]=2;v[treble]=6.6f;
            v[delay]=1;v[timeMs]=375;v[delayMix]=5.8f;v[feedback]=5.2f;v[space]=1;
            break;
        case 3:
            v[output]=-12.5f;
            v[channel]=0;v[gain]=3.5f;v[cabType]=2;v[mic]=5.2f;
            v[chorus]=1;v[chorusRate]=.36f;v[chorusMix]=5.8f;
            v[reverb]=1;v[decay]=6.1f;v[verbMix]=5.5f;v[damp]=3;v[space]=3;
            break;
        case 4:
            v[output]=-10;
            v[channel]=1;v[gain]=3.8f;v[cabType]=2;v[mid]=5;v[treble]=6.4f;
            v[space]=2;v[reverb]=1;v[decay]=1.2f;v[verbMix]=1.9f;
            break;
        case 5:
            v[output]=-10.5f;
            v[channel]=1;v[gain]=7.1f;v[cabType]=1;v[mid]=6.7f;v[depth]=3;
            v[boost]=1;v[drive]=1.1f;v[rift::tone]=5.8f;v[level]=6;v[lowCut]=112;
            break;
        case 6:
            v[output]=-14;
            v[band1]=-2.5f;v[band5]=1.5f;v[band7]=2;
            v[gain]=7.6f;v[bass]=4.3f;v[mid]=5.5f;v[presence]=4.7f;v[depth]=4;
            v[boost]=1;v[drive]=1.2f;v[level]=8.3f;v[cabType]=1;v[mic]=4.5f;
            v[lowCut]=115;v[tightness]=7;v[impact]=2;
            break;
        case 7:
            v[band1]=1;v[band2]=2;v[output]=-15;
            v[gain]=7.3f;v[bass]=3.7f;v[depth]=3.8f;v[treble]=5.9f;v[impact]=3;
            v[boost]=1;v[drive]=1.1f;v[level]=8.4f;v[rift::tone]=5.4f;v[tightness]=8.5f;v[lowCut]=93;
            break;
        case 8:
            v[output]=-15;v[band5]=1.5f;
            v[gain]=8.6f;v[mid]=6.8f;v[treble]=5;v[presence]=4.5f;v[sensitivity]=7.5f;
            v[mic]=5;v[boost]=1;v[drive]=1.5f;v[level]=7.9f;v[stringNoise]=.9f;
            v[delay]=1;v[timeMs]=320;v[delayMix]=2.8f;v[feedback]=3.6f;
            v[reverb]=1;v[verbMix]=1.8f;v[decay]=2.6f;
            break;
        case 9:
            v[channel]=1;v[cabType]=1;v[fuzz]=1;v[fuzzAmount]=6.4f;v[fuzzTone]=3;
            v[oct]=1;v[octaveMix]=4.2f;v[gain]=4;v[lowCut]=88;v[highCut]=5800;
            break;
    }
    return v;
}
}
