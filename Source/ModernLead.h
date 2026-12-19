#pragma once
#include "AudioMath.h"

namespace rift {
// A second native Lead voicing. The low string drives a separate envelope
// upstream of the boost, where its fundamental is still present. No lookahead,
// delay line, oscillator or pitch tracking. The existing input gate is untouched.
struct ModernLead {
    Filter rumble,fundamental,lowerMid,noteHP,noteLP,edgeHP;
    Filter weight,chest,box,bite,fizz,top;
    One trim,roll;
    float up=0,down=0,memory=0,settle=0,release=0,preCut=0,preTop=0;
    float bass=0,mid=0,edge=0,bed=0,bodyBed=0,peak=0;
    float punch=0,pressure=0,rest=1,abrasion=0,sub=0,texture=1,boost=1,ring=0;
    void prepare(float sr){
        auto time=[sr](float ms){return 1.f-std::exp(-1000.f/(sr*ms));};
        up=time(1.15f);down=time(9);memory=time(48);settle=time(2.2f);release=time(24);
        preCut=1-std::exp(-2*pi*206/sr);preTop=1-std::exp(-2*pi*2050/sr);
        rumble.design(sr,43,.70f,0,-1);
        fundamental.design(sr,206,.73f,0,1);
        lowerMid.design(sr,184,.75f,0,1);
        noteHP.design(sr,215,.71f,0,-1);noteLP.design(sr,1570,.73f,0,1);
        edgeHP.design(sr,2590,.77f,0,-1);
        weight.design(sr,94,.98f,5.3f);chest.design(sr,203,1.12f,2.8f);
        box.design(sr,467,.78f,-3.5f);bite.design(sr,1630,.85f,1.35f);
        fizz.design(sr,3630,1.03f,-4.7f);top.design(sr,6350,.73f,0,1);
    }
    static float unit(float x){return std::clamp(x,0.f,1.f);}
    void follow(float& value,float sample){
        const float m=std::abs(sample);
        value+=(m-value)*(m>value?up:down);
    }
    float shape(float sample,const Values& v){
        const float x=rumble.tick(sample);
        const float low=fundamental.tick(x);
        follow(bass,low);follow(mid,noteLP.tick(noteHP.tick(x)));follow(edge,edgeHP.tick(x));
        const float signal=mid+.86f*bass;
        bed+=memory*(signal-bed);bodyBed+=memory*(bass-bodyBed);
        // Keep broadband pick clicks out of the low-string detector.
        const float u=v[stringNoise]*.1f;
        const float amount=u<.5f?1.84f*u:.92f+.16f*(u-.5f);
        const float scrape=unit((edge/(signal+.000025f)-.43f)*1.46f)*amount;
        abrasion+=settle*(scrape-abrasion);
        const float attack=unit((signal-bed)/(.004f+bed));
        const float kick=unit((bass-bodyBed)/(.003f+bodyBed));
        const float onset=std::max(attack,kick*.85f)*(1.f-.67f*unit(scrape));
        punch+=(onset-punch)*(onset>punch?up:release);
        pressure+=(kick-pressure)*(kick>pressure?up:release);
        // Relative decay control only engages after a strong note. Quiet
        // sustained input alone never acquires an absolute cut-off threshold.
        peak=std::max(signal,peak*(1.f-.43f*memory));
        const float tail=unit((.48f*peak-signal)/(.25f*peak+.0001f))*unit((peak-.004f)*95.f);
        const float touch=unit(mid*640.f)/(1.f+mid*128.f)*(1.f-unit(scrape));
        const float softness=1.f/(1.f+signal*100.f);
        const float tension=v[tightness]*.1f;
        // A damped string often keeps vibrating after its upper harmonics
        // have died. Let the initial low cycle through, then release the
        // resonance as the midrange disappears. Picked notes reopen it.
        const float hollow=unit((bass/(mid+.0003f)-1.48f)*.51f);
        const float residue=hollow*(1.f-.91f*pressure)*(1.f-.93f*punch);
        ring+=(residue-ring)*(residue>ring?down:settle);
        const float level=1.f-(.36f+.36f*tension)*tail*(1.f-touch*.68f);
        rest+=settle*(level-rest);
        const float finger=(v[sensitivity]-5.f)*touch;
        boost+=settle*((1.33f+.83f*softness+.15f*finger)*(1.f-.85f*abrasion)-boost);
        texture+=settle*((1.f+.51f*touch+.13f*finger+.81f*touch*softness*unit(mid/(.0004f+bass)-.58f))*(1.f-.94f*abrasion)-texture);
        // Shape the signal hitting the clipping stages separately from the
        // short low-frequency contribution that reaches the speaker.
        sub=lowerMid.tick(low);
        const float lean=x-(.14f+.61f*tension)*trim.lp(x,preCut);
        const float rolled=roll.lp(lean,preTop);
        return (rolled+(lean-rolled)*(.74f-.54f*abrasion))*boost;
    }
    float recover(float x,const Values& v){
        const float hit=v[impact]*.1f;
        const float body=weight.tick(chest.tick(x));
        const float grind=top.tick(fizz.tick(bite.tick(box.tick(body))));
        const float lower=sat(sub*(16.f+v[gain]*2.f));
        const float transient=punch*(.86f+hit*.54f);
        const float punchBass=lower*(.13f+.54f*pressure+.44f*transient);
        const float damp=1.f-ring*(.38f+.5f*v[tightness]*.1f);
        // Keep the level around the default voice as Impact is raised.
        const float compensation=.95f/(1.f+.29f*hit);
        return (grind+punchBass)*rest*damp*texture*(.74f+transient)*compensation;
    }
};
}
