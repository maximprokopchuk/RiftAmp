#pragma once
#include "AudioMath.h"

namespace rift {
// Host-rate side chain for the new lead channels and saved Razor Strike tones.
// Keep a single envelope so two release curves cannot hollow out the note.
struct StrikeTiming {
    float bass,edge,air,trim,roll,rise,release,memory,relax,settle,slew;
    void prepare(float rate){
        auto hz=[rate](float f){return -std::expm1(-2*pi*f/rate);};
        auto ms=[rate](float t){return -std::expm1(-1000/(t*rate));};
        bass=hz(195);edge=hz(900);air=hz(2850);trim=hz(170);roll=hz(2900);
        rise=ms(.8f);release=ms(11);memory=ms(46);relax=ms(26);settle=ms(2.4f);slew=ms(7.f);
    }
};
// Gain changes are applied to the output of fixed bandpasses. No
// coefficient jumps or filter resets when a knob moves during a note.
struct StrikeContour {
    Filter definition,projection;
    float high=0,air=0,targetHigh=0,targetAir=0,accent=0;
    bool initial=true;
    void prepare(float rate){
        auto band=[rate](Filter& f,float hz,float q){
            f.design(rate,hz,q,0);
            f.b0=.5f*(1.f-f.a2);f.b1=0;f.b2=-f.b0;
        };
        band(definition,1720,.95f);band(projection,2770,1.08f);
    }
    void set(const Values& v){
        auto knob=[&](int i){return (std::isfinite(v[i])?std::clamp(v[i],0.f,10.f):spec[i].def)-5.f;};
        const float t=knob(treble),p=knob(presence);
        targetHigh=lin(2.4f+t*(t<0?1.32f:.78f))-1.f;
        targetAir=lin(.15f+p*(p<0?1.36f:.91f))-1.f;
        if(initial){high=targetHigh;air=targetAir;initial=false;}
    }
    float tick(float x,const StrikeTiming& k,float bass,float body,float hit){
        // Measure the low-string share before saturation. Let the attack
        // through briefly, then release the upper mids on sustained notes.
        const float low=std::clamp((bass-.38f*body)/(.24f*(bass+body)+.0003f),0.f,1.f);
        accent+=k.settle*(hit*low-accent);
        high+=k.slew*(targetHigh-high);air+=k.slew*(targetAir-air);
        x+=definition.tick(x)*(high+.90f*accent);
        x+=projection.tick(x)*(air+.68f*accent);
        return x*(1.f+.155f*accent);
    }
};

struct StrikeResponse {
    StrikeContour contour;
    One low,pick,air,trim,roll;
    Filter bottom,lowMid,upperMid,bite,rumble;
    float bass=0,body=0,edge=0,hiss=0,bed=0,detail=0,hit=0,rest=0,rub=0,touch=0;
    void prepare(float rate,bool focused=false){
        if(focused){
            // Trim the sub-bass, keep the second and third harmonics of low E.
            // These filters run after saturation, before the head's own stack.
            rumble.design(rate,98,.71f,0,-1);
            bottom.design(rate,118,.70f,2.2f);
            lowMid.design(rate,257,.88f,1.5f);
            upperMid.design(rate,1130,.88f,-4.8f);
            bite.design(rate,4890,.72f,6.6f);
            return;
        }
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
    float shape(float x,const StrikeTiming& k,const Values& v,bool focused=false){
        const float fundamental=low.lp(x,k.bass), pitched=air.lp(x,k.air);
        follow(bass,fundamental,k);
        follow(body,pitched-fundamental,k);
        follow(edge,pick.hp(pitched,k.edge),k);
        follow(hiss,x-pitched,k);
        const float note=body+.62f*bass;
        bed+=k.memory*(note-bed);detail+=k.memory*(edge-detail);
        // Friction has little pitched energy. Preserve a quiet finger tap
        // without boosting a high-frequency scrape between low notes.
        // On the new heads only reject sustained high-band dominance, with
        // a bounded attenuation even at the top of the control.
        const float scrape=focused?unit((hiss/(note+.00012f)-.62f)*1.35f)
                                   :unit((hiss/(note+.0001f)-.36f)*1.6f);
        const float noise=v[stringNoise]*.1f;
        const float rejection=focused?.69f*noise:noise<.7f?1.40f*noise:.98f+(noise-.7f)/15.f;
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
    void prepareStrike(float rate){
        prepare(rate,true);
        bite.design(rate,4450,.84f,3.8f);
        contour.prepare(rate);
    }
    float recover(float x,const Values& v,bool focused=false){
        const float tone=bite.tick(upperMid.tick(lowMid.tick(bottom.tick(rumble.tick(x)))));
        const float attack=1.f+hit*(focused?.023f*v[impact]:.12f+.039f*v[impact]);
        const float stop=1.f-rest*(focused?.018f*v[tightness]:.18f+.043f*v[tightness]);
        return tone*attack*stop*(1.f-.98f*rub)*(1.f+.087f*v[sensitivity]*touch)*.89f;
    }
};
}
