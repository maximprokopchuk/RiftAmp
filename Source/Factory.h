#pragma once
#include "Factory024.h"

namespace rift::factory {
// The DAW and MIDI enumerate only this bank. Stored IDs are append-only so
// old set lists still resolve to their original amps, settings and names.
struct Tone {
    const char* name;
    const char* genre;
    const char* genreRu;
    Head head;
    PowerSettings stage;
};
inline constexpr Tone bank[]={
    // Tube, speaker voice, sag, bias, resonance, response, mic positions and distances.
    {"Tight Chugs",   "Dry / palm mutes", "Сухой / мьюты",     Head::Strike,  {}},
    {"Studio Clean",  "Dry / funk",       "Сухой / фанк",      Head::Rift,    {2,3,3,5,4,6,31,68,3,4}},
    {"Dotted Eighth", "Clean / delay",    "Чистый / дилей",    Head::Crown,   {0,0,4,5,4,5,26,60,3,4}},
    {"Slow Bloom",    "Ambient / chorus", "Эмбиент / хорус",   Head::Rift,    {2,0,6,5,6,4,34,63,3,5}},
    {"Touch Blues",   "Edge of breakup",  "Грань перегруза",   Head::Crown,   {1,3,7,6,5,4,33,60,2,4}},
    {"Brit Crunch",   "Dry / rock riff",  "Сухой / рок-рифф",  Head::Crown,   {1,0,5,6,5,6,32,55,2,4}},
    {"Drop Wall",     "Dry / low chords", "Сухой / низкий строй",Head::Caldera,{2,2,3,5,4,6,22,55,2,2}},
    {"Thrash Cut",    "Dry / fast riffs", "Сухой / трэш",     Head::Forge,   {3,1,2,5,4,6,30,58,2,3}},
    {"Singing Lead",  "Lead / delay",     "Соло / дилей",      Head::Forge,   {2,0,6,6,4,4,31,61,3,4}},
    {"Tap Lead",      "Dry / legato",     "Сухой / легато",    Head::Strike,  {0,1,5,5,4,4,41,62,2,5}}
};
inline constexpr int size=int(std::size(bank));
inline constexpr int first=v024::end;
inline constexpr int end=first+size;
inline constexpr int head(int p){return int(bank[p].head);}
inline constexpr int storedHead(int id){return id<first?v024::storedHead(id):head(id-first);}
inline constexpr const char* name(int id){return id<first?v024::name(id):bank[id-first].name;}
inline constexpr const char* genre(int id,bool ru){
    if(id<numPresets)return genres[id];
    if(id<first)return v024::bank[id-numPresets].genre;
    return ru?bank[id-first].genreRu:bank[id-first].genre;
}
inline Values tone(int p){
    Values v{};
    for(int i=0;i<rift::count;i++)v[i]=spec[i].def;
    // Dry by construction. Every spatial effect below is a deliberate opt-in.
    v[gate]=-90;v[boost]=v[delay]=v[reverb]=v[space]=v[chorus]=v[phaser]=0;
    v[stringNoise]=1.5f;
    auto amp=[&](int ch,float g,float b,float m,float t,float pr,float dep,float vol){
        v[channel]=float(ch);v[gain]=g;v[bass]=b;v[mid]=m;v[treble]=t;
        v[presence]=pr;v[depth]=dep;v[master]=vol;
    };
    auto cab=[&](int type,float blend,float lo,float hi,float out){
        v[cabType]=float(type);v[mic]=blend;v[lowCut]=lo;v[highCut]=hi;v[output]=out;
    };
    auto push=[&](float d,float colour,float volume){
        v[boost]=1;v[drive]=d;v[rift::tone]=colour;v[level]=volume;
    };
    switch(p){
        case 0: // Short, percussive stops. Keep low end after the distortion.
            amp(2,7.8f,2.9f,5.9f,4.7f,4.1f,4.2f,6.3f);
            push(.7f,4.8f,8.9f);cab(0,3.4f,85,8360,-14.5f);
            v[tightness]=8.2f;v[sensitivity]=5.6f;v[impact]=4.2f;
            v[band1]=1.6f;v[band2]=.7f;v[band3]=-1.5f;v[band5]=1.9f;v[band6]=-.8f;
            break;
        case 1: // Headroom and a bright attack for muted single notes.
            amp(0,1.8f,3.9f,4.3f,6.7f,5.2f,3,7.2f);cab(2,2.7f,89,11300,-8.7f);
            v[band2]=-1.4f;v[band5]=1.2f;v[band6]=.9f;
            break;
        case 2: // Three sixteenths at 120 BPM. Keep the gaps between repeats clear.
            amp(0,3.6f,3.2f,4.6f,6.7f,5.3f,3.6f,6.9f);cab(2,3.8f,117,9850,-9.9f);
            v[band2]=-1.7f;v[band4]=.9f;v[band6]=1.3f;
            v[delay]=1;v[timeMs]=375;v[delayMix]=4.1f;v[feedback]=4.4f;
            break;
        case 3: // Broad, slow modulation and a dark decay, no rhythmic repeats.
            amp(0,3.9f,4.6f,4.1f,5.8f,4.6f,4.8f,6.7f);cab(2,4.5f,107,9150,-10.5f);
            v[band3]=-1.2f;v[band6]=1;
            v[chorus]=1;v[chorusRate]=.23f;v[chorusMix]=4.5f;
            v[reverb]=1;v[decay]=5.4f;v[verbMix]=4.6f;v[damp]=5.8f;
            break;
        case 4: // Soft strokes clean up. Harder accents break into crunch.
            amp(1,3.5f,4,6.2f,5.8f,4.8f,4,6.8f);cab(2,4.9f,78,7950,-10.7f);
            v[band1]=.9f;v[band4]=1;v[band6]=-1.2f;
            v[space]=1.1f;break;
        case 5: // Unboosted British crunch with a forward midrange.
            amp(1,7.9f,4,7.2f,6.2f,5.2f,4.6f,7.4f);cab(1,4.1f,94,7640,-11.6f);
            v[band2]=-.9f;v[band3]=1.1f;v[band5]=1.3f;
            break;
        case 6: // More low-mid weight for wide intervals and double tracking.
            amp(2,6.7f,3.3f,5.1f,6.4f,5.6f,4.6f,6.1f);
            push(.5f,5.4f,8.4f);cab(0,2.4f,88,8210,-15.1f);
            v[band1]=-1.6f;v[band2]=.4f;v[band3]=-.6f;v[band4]=1.9f;v[band5]=2.4f;
            v[tightness]=7.1f;v[impact]=2.4f;v[sensitivity]=4.8f;
            break;
        case 7: // Less saturation and bass to separate quick downstrokes.
            amp(2,6.4f,3.7f,5.3f,5.8f,4.5f,4.3f,6.3f);
            push(.4f,5.7f,8.2f);cab(0,3.6f,90,7900,-16.6f);
            v[band1]=1.7f;v[band2]=.7f;v[band3]=-.6f;v[band4]=1.1f;v[band5]=1.4f;
            v[tightness]=8.8f;v[impact]=3.8f;v[sensitivity]=5.3f;
            break;
        case 8: // Singing bends over a short, low-level trail.
            amp(2,8.1f,3.6f,7.2f,4.9f,3.9f,4.1f,6.6f);
            push(1.2f,4.2f,7.3f);cab(1,4.6f,108,7390,-15);
            v[band2]=-.8f;v[band4]=1.7f;v[band6]=-1.5f;
            v[sensitivity]=7.4f;v[tightness]=4.1f;v[stringNoise]=.7f;
            v[delay]=1;v[timeMs]=347;v[delayMix]=1.9f;v[feedback]=3.2f;
            v[reverb]=1;v[decay]=1.8f;v[verbMix]=1.3f;v[damp]=6.4f;
            break;
        case 9: // Low rejection and softer pick emphasis for quiet hammer-ons.
            amp(2,8.8f,3.4f,6.8f,4.1f,3.2f,3.7f,6.5f);
            push(1.8f,3.6f,7.6f);cab(0,5.4f,109,7090,-11.4f);
            v[band2]=-.9f;v[band4]=2.1f;v[band5]=.5f;v[band6]=-1.9f;
            v[tightness]=3.9f;v[sensitivity]=8.7f;v[stringNoise]=.3f;
            break;
    }
    return v;
}
inline Values storedTone(int id){
    if(id<numPresets)return preset(id);
    return id<first?v024::tone(id-numPresets):tone(id-first);
}
}
