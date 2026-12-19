#pragma once
#include "AudioMath.h"
namespace rift {
// A side chain at host rate, tapped ahead of the boost. Follow the leading
// edge of a note independently of its slower fundamental. Never delay audio.
struct RazorTiming {
    float bass,edge,air,attack,decay,memory,hold,fall,settle,relax;
    void prepare(float rate){
        auto hz=[rate](float f){return -std::expm1(-2*pi*f/rate);};
        auto ms=[rate](float t){return -std::expm1(-1000/(t*rate));};
        bass=hz(220);edge=hz(910);air=hz(3100);
        attack=ms(.44f);decay=ms(5.5f);memory=ms(30);
        hold=ms(75);fall=ms(11);settle=ms(2.1f);relax=ms(.85f);
    }
};
struct RazorResponse {
    One low,cut,top;
    float bass=0,body=0,edge=0,bed=0,detail=0,peak=0,hit=0,rest=0,touch=0;
    void follow(float& value,float sample,const RazorTiming& k){
        const auto level=std::abs(sample);
        value+=(level-value)*(level>value?k.attack:k.decay);
    }
    float gainFor(float x,const RazorTiming& k,const Values& v){
        auto unit=[](float f){return std::clamp(f,0.f,1.f);};
        const auto fundamental=low.lp(x,k.bass);
        const auto tone=top.lp(x,k.air);
        follow(bass,fundamental,k);
        follow(body,tone-fundamental,k);
        follow(edge,cut.hp(tone,k.edge),k);
        const float note=body+.58f*bass;
        bed+=k.memory*(note-bed);detail+=k.memory*(edge-detail);
        // A new pick can arrive while a bass note is still ringing. A little
        // harmonic support is required before a pick scrape gets an accent.
        const float pick=unit((edge-detail*1.24f)/(.0017f+detail))*unit(note*280);
        const float onset=unit((note-bed*1.16f)/(.004f+bed));
        const float drive=std::max(pick*.86f,onset);
        hit+=(drive-hit)*(drive>hit?k.attack:k.fall);
        peak=std::max(note,peak*(1-k.hold));
        const float decay=unit((peak*.77f-note)/(.58f*peak+.0001f))*unit((peak-.003f)*120);
        const float muted=unit((bass/(body+.0003f)-.86f)*.86f);
        // Reduce ringing on muted notes, leaving an even held chord alone.
        // The last part of Tight deliberately favours staccato playing.
        const float stop=unit((v[tightness]-8.6f)/1.4f);
        const float damping=std::max(decay,muted*(.22f+.58f*mix(decay,1.f,stop)))*(1-hit);
        rest+=(damping-rest)*(damping>rest?k.settle:k.relax);
        // Quiet pitched notes lose less level than a fading low rumble.
        const float voiced=unit((body-edge*.9f)*790)*unit(body/(bass+.0002f));
        const float light=voiced/(1+note*106.f);
        touch+=(light-touch)*k.settle;
        const float punch=.40f+.035f*v[impact];
        const float damp=.10f+.066f*v[tightness];
        const float sustain=touch*(.52f+.087f*v[sensitivity])*(1.f-.8f*hit);
        return (.77f+punch*hit+sustain)*(1-rest*damp*(1-touch))*.91f;
    }
};
}
