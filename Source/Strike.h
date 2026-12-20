#pragma once
#include "AudioMath.h"

namespace rift {
// Host-rate side chain for Razor Lead. Keep a single envelope around the
// cascade, so two independent release curves cannot hollow out the note.
struct StrikeTiming {
    float bass,edge,air,trim,roll,rise,release,memory,relax,settle;
    void prepare(float rate){
        auto hz=[rate](float f){return -std::expm1(-2*pi*f/rate);};
        auto ms=[rate](float t){return -std::expm1(-1000/(t*rate));};
        bass=hz(195);edge=hz(900);air=hz(2850);trim=hz(170);roll=hz(2900);
        rise=ms(.8f);release=ms(11);memory=ms(46);relax=ms(26);settle=ms(2.4f);
    }
};
struct StrikeResponse {
    One low,pick,air,trim,roll;
    Filter bottom,lowMid,upperMid,bite,rumble;
    float bass=0,body=0,edge=0,hiss=0,bed=0,detail=0,hit=0,rest=0,rub=0,touch=0;
    void prepare(float rate){
        // Keep the low-string fundamental, clear the lower mids and
        // restore pick harmonics before the speaker rolls them off.
        rumble.design(rate,57,.74f,0,-1);
        bottom.design(rate,101,.62f,8.f);
        lowMid.design(rate,337,.56f,-5.7f);
        upperMid.design(rate,1930,.68f,-4.f);
        bite.design(rate,5600,.66f,9.5f);
    }
    static float unit(float x){return std::clamp(x,0.f,1.f);}
    void follow(float& value,float sample,const StrikeTiming& k){
        const auto level=std::abs(sample);
        value+=(level-value)*(level>value?k.rise:k.release);
    }
    float shape(float x,const StrikeTiming& k,const Values& v){
        const float fundamental=low.lp(x,k.bass), pitched=air.lp(x,k.air);
        follow(bass,fundamental,k);
        follow(body,pitched-fundamental,k);
        follow(edge,pick.hp(pitched,k.edge),k);
        follow(hiss,x-pitched,k);
        const float note=body+.62f*bass;
        bed+=k.memory*(note-bed);detail+=k.memory*(edge-detail);
        // Friction has little pitched energy. Preserve a quiet finger tap
        // without boosting a high-frequency scrape between low notes.
        const float scrape=unit((hiss/(note+.0001f)-.36f)*1.6f);
        const float noise=v[stringNoise]*.1f;
        const float rejection=noise<.7f?1.40f*noise:.98f+(noise-.7f)/15.f;
        rub+=k.settle*(scrape*rejection-rub);
        const float finger=unit((body-edge*.83f)*680.f)/(1.f+95.f*note);
        touch+=k.settle*(finger*(1-scrape)-touch);
        const float attack=std::max(unit((note-bed)/(.003f+bed)),
                                    unit((edge-1.08f*detail)/(.0015f+detail))*unit(240.f*note));
        const float pulse=attack*(1.f-scrape*.83f);
        hit+=(pulse-hit)*(pulse>hit?k.rise:k.relax);
        const float tail=unit((.48f*bed-note)/(.34f*bed+.0001f))*unit(bed*230.f);
        rest+=k.settle*(tail*(1.f-hit)*(1.f-touch)-rest);
        const float lean=x-(.14f+v[tightness]*.044f)*trim.lp(x,k.trim);
        const float smooth=roll.lp(lean,k.roll);
        return (smooth+(lean-smooth)*(.94f-.82f*rub))*
               (2.1f+.54f*v[sensitivity]*touch)*(1.f-.97f*rub);
    }
    float recover(float x,const Values& v){
        const float tone=bite.tick(upperMid.tick(lowMid.tick(bottom.tick(rumble.tick(x)))));
        const float attack=1.f+hit*(.12f+.039f*v[impact]);
        const float stop=1.f-rest*(.18f+.043f*v[tightness]);
        return tone*attack*stop*(1.f-.98f*rub)*(1.f+.087f*v[sensitivity]*touch)*.89f;
    }
};
}
