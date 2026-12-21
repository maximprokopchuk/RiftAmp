#pragma once
#include "AmpHeads.h"
#include "Razor.h"
#include "Strike.h"
#include "ModernLead.h"
#include "Route.h"
#include "CabinetData.h"
#include "PowerCabData.h"
#include <vector>
#include <numeric>
namespace rift {
struct Line {
    std::vector<float> data;
    int pos=0;
    bool priming=false;
    void size(int n){data.assign(n+4,0);pos=0;priming=false;}
    // Discard a tail on the audio thread without clearing up to 1.2 s of RAM.
    // Until the first wrap, only [0,pos) belongs to this activation.
    void discard() noexcept {pos=0;priming=true;}
    float tap(float samples) const {
        float p=pos-samples;
        if(p<0)p+=float(data.size());
        const int a=int(p)%int(data.size()),b=(a+1)%int(data.size());
        if(priming)return mix(a<pos?data[a]:0.f,b<pos?data[b]:0.f,p-int(p));
        return mix(data[a],data[b],p-int(p));
    }
    void push(float x){data[pos]=x;if(++pos==(int)data.size()){pos=0;priming=false;}}
};
struct Pitch {
    Line ring;
    float phase=0,window=0;
    bool lowTune=false;
private:
    // The classic heads are 22 ms apart. At 68.18 Hz that is 1.5 periods,
    // so the heads can cancel. Low Tune splices at a matching period instead.
    // Analyse only a short low-passed history. The audio itself stays full rate.
    std::array<float,256> history{};
    int stride=1,substep=0,write=0,fadeLength=0,fade=0;
    float rate=48000,filter=0,lp1=0,lp2=0,delay=0,destination=0;
    int untilAnalysis=0;
    float hop=0,blend=0;
    bool tracking=false;
    float period() const noexcept {
        const float coarse=rate/stride;
        const int length=int(.025f*coarse),first=int(.007f*coarse),last=int(.027f*coarse);
        // <= 4 kHz after decimation. At most 100 samples x 83 lags per 10 ms update.
        std::array<float,112> corr{};
        double energy=0;
        for(int i=1;i<=length;i++){
            const double x=history[(write-i)&255];
            energy+=x*x;
        }
        if(energy<1.e-10)return 0;
        for(int lag=first-1;lag<=last+1;++lag){
            double yy=0,xy=0;
            for(int i=1;i<=length;i++){
                double x=history[(write-i)&255],y=history[(write-i-lag)&255];
                yy+=y*y;xy+=x*y;
            }
            if(yy>1.e-10)corr[lag]=float(xy/std::sqrt(energy*yy));
        }
        int peak=0;
        for(int lag=first;lag<=last;++lag){
            if(corr[lag]>.82f && corr[lag]>corr[lag-1] && corr[lag]>=corr[lag+1]
               && corr[lag]>corr[peak]+.003f)peak=lag;
        }
        if(!peak)return 0;
        const float l=corr[peak-1],r=corr[peak+1];
        const float frac=.5f*(r-l)/std::max(1.e-8f,2*corr[peak]-l-r);
        return (peak+frac)*stride;
    }
    float aligned(float x,float ratio,float legacy,float dominantDelay) noexcept {
        if(!tracking){
            tracking=true;history.fill(0);write=substep=0;lp1=lp2=0;
            untilAnalysis=int(.03f*rate);hop=blend=0;
        }
        lp1+=filter*(x-lp1);lp2+=filter*(lp1-lp2);
        if(++substep==stride){
            substep=0;history[write]=lp2;write=(write+1)&255;
        }
        // Keep the original transient response on sparse or unpitched input.
        if(--untilAnalysis<=0){untilAnalysis=int(.01f*rate);hop=period();}
        const bool locked=lowTune && hop>0;
        if(blend==0){
            if(!locked)return legacy;
            delay=dominantDelay;fade=0;
        }
        blend=std::clamp(blend+(locked?1.f:-1.f)/fadeLength,0.f,1.f);
        const float step=1.f-ratio;
        delay+=step;
        // Each read head advances at the requested ratio. Move its starting
        // point by one measured period to keep the reads inside the delay line.
        if(fade)destination+=step;
        else if(locked){
            if(step>0 && delay>=rate*.029f){destination=delay-hop;fade=fadeLength;}
            if(step<0 && delay<=rate*.006f){destination=delay+hop;fade=fadeLength;}
        }
        const float result=ring.tap(std::clamp(delay,2.f,window+2.f));
        float shifted=result;
        if(fade){
            const float alt=ring.tap(std::clamp(destination,2.f,window+2.f));
            const float w=1.f-float(--fade)/fadeLength;
            if(!fade)delay=destination;
            shifted=mix(result,alt,w*w*(3.f-2.f*w));
        }
        return mix(legacy,shifted,blend);
    }
public:
    void discard() noexcept {
        ring.discard();phase=blend=0;tracking=false;
    }
    void prepare(float sr){
        *this=Pitch{};
        window=sr*.044f;ring.size(int(window)+8);rate=sr;
        stride=std::max(1,int(std::ceil(sr/4000.f)));
        fadeLength=std::max(1,int(.004f*sr));
        filter=1.f-std::exp(-2*pi*920.f/sr);
    }
    float tick(float x,float ratio){
        float out=x;
        if(ratio!=1){
            phase+=(1-ratio)/window; phase-=std::floor(phase);
            const float p2=phase+(phase<.5f?.5f:-.5f);
            float w=.5f-.5f*std::cos(2*pi*phase);
            out=mix(ring.tap(2+window*p2),ring.tap(2+window*phase),w);
            if(lowTune||blend>0)out=aligned(x,ratio,out,2+window*(w>=.5f?phase:p2));
            else tracking=false;
        }else{tracking=false;blend=0;}
        ring.push(x);return out;
    }
};
// Cascaded polyphase allpass sections implement the 2x interpolation and decimation filters.
struct Halfband {
    float state[6]{};
    float step(float x,int branch){
        constexpr float poles[]={.060297391f,.412590720f,.772715654f,.215971445f,.604358626f,.923886139f};
        for(int i=branch*3;i<branch*3+3;++i){
            const float out=x*poles[i]+state[i];state[i]=x-out*poles[i];x=out;
        }
        return x;
    }
};
// Keep the two branches in chronological order. A nested pair runs at 4x.
struct HalfbandPair {
    Halfband up,down;
    float previousOdd=0;
    template<class Process>
    float tick(float x,Process&& process){
        const float even=process(up.step(x,0));
        const float odd=process(up.step(x,1));
        const float y=.5f*(down.step(even,0)+previousOdd);
        previousOdd=down.step(odd,1);
        return y;
    }
};
struct Verb {
    Line path[4];
    One dull[4];
    float times[4]{},g[4]{},cut=0;
    void prepare(float sr){
        const float ms[]={.0297f,.0371f,.0411f,.0437f};
        for(int i=0;i<4;i++){times[i]=float(1|int(ms[i]*sr));path[i].size(int(times[i]));}
    }
    void discard() noexcept {
        for(auto& line:path)line.discard();
        for(auto& filter:dull)filter={};
    }
    void update(float sr,float t,float damping){
        for(int i=0;i<4;i++)g[i]=lin(-60*times[i]/(sr*t));
        cut=1-std::exp(-2*pi*(13500-1190*damping)/sr);
    }
    void tick(float& l,float& r,float wet){
        float y[4]{};
        for(int i=0;i<4;i++)y[i]=dull[i].lp(path[i].tap(times[i]),cut);
        const float s=.5f*(y[0]+y[1]+y[2]+y[3]);
        const float inject[]={l,r,-r,l};
        for(int i=0;i<4;i++)path[i].push(.38f*inject[i]+(y[i]-s)*g[i]);
        l+=wet*(y[0]-y[1]+y[2]); r+=wet*(y[1]+y[2]-y[3]);
    }
};
// Level and tone are shaped before the Lead channel clips. A broadband
// threshold cannot distinguish a quiet fretted note from a louder rub.
struct LeadInput {
    Filter rumble,midHP,midLP,edgeHP,weight,bark,fizz;
    One low,soft,body;
    Filter palm,edgeBand;
    float impactMix=0,accent=0,release=0;
    float note=0,base=0,edge=0,slow=0,drive=1,texture=1,boost=0;
    float rise=0,fall=0,average=0,smooth=0,cut=0,top=0,thump=0;
    void prepare(float sr){
        auto k=[sr](float sec){return 1.f-std::exp(-1.f/(sec*sr));};
        rise=k(.0017f);fall=k(.011f);average=k(.048f);smooth=k(.0018f);
        cut=k(1/(2*pi*175));top=k(1/(2*pi*1520));thump=k(1/(2*pi*162));
        palm.design(sr,178,.68f,0,1);
        edgeBand.design(sr,2150,.84f,0,1);
        release=k(.019f);
        rumble.design(sr,178,.68f,0,1);
        midHP.design(sr,300,.82f,0,-1);midLP.design(sr,1550,.70f,0,1);
        edgeHP.design(sr,2440,.74f,0,-1);
        weight.design(sr,130,.94f,5.8f);bark.design(sr,394,.86f,-2.5f);
        fizz.design(sr,3260,1.3f,-1.7f);
    }
    void follow(float& value,float sample){
        float mag=std::abs(sample);
        value+=(mag-value)*(mag>value?rise:fall);
    }
    float shape(float x,const Values& controls){
        follow(base,rumble.tick(x));follow(edge,edgeHP.tick(x));
        follow(note,midLP.tick(midHP.tick(x)));
        slow+=average*(note-slow);
        const float support=note+.000012f;
        const float scrape=std::clamp((edge/support-.52f)*1.58f,0.f,1.f);
        const float bottom=std::clamp((base/support-1.45f)*.40f,0.f,1.f);
        const float softNote=1.f/(1.f+note*72.f);
        const float attack=std::clamp((note-slow)/(slow+.011f),0.f,1.f);
        const float noise=std::max(scrape,bottom);
        // Keep note detection independent from the distortion and do not raise
        // the gate. Reject bright unpitched transients from the accent path.
        impactMix=controls[impact]*.1f;
        const float hit=attack*(1.f-.78f*scrape)*std::min(1.f,note*450.f);
        accent+=(hit-accent)*(hit>accent?rise:release);
        // Fade all three attenuation paths together, preserving the note
        // detector even when attenuation is off. At 10 a residual remains.
        const float u=(controls[stringNoise]-5.f)*.2f;
        const float rejection=1.f+u*(.12f-.88f*std::min(u,0.f));
        const float suppressed=noise*rejection;
        // Keep a little pick edge on the initial transient, rein in sustained
        // string friction, and lift quiet notes with energy in the mid band.
        const float finger=softNote*softNote*std::min(1.f,note*700.f)*(1.f-noise);
        // Keep sensitivity tied to quiet, pitched input. A little post-amp
        // gain maintains the effect when the preamp is already saturated.
        const float touch=(controls[sensitivity]-5.f)*finger;
        drive+=smooth*((1.f+.77f*softNote)*(1.f+.14f*touch)*(1.f-.78f*suppressed)-drive);
        texture+=smooth*((1.f-.82f*suppressed)*(1.f-.13f*softNote+.66f*finger+.12f*touch)-texture);
        boost+=smooth*(attack-boost);
        // Reduce bass entering the clipping stages without thinning the
        // entire output. The original 175 Hz shelf sits at the midpoint.
        const float amount=controls[tightness]-5.f;
        const float depth=.31f+amount*(amount>0?.096f:.062f);
        const float tight=x-depth*low.lp(x,cut);
        const float rolled=soft.lp(tight,top);
        return (rolled+(tight-rolled)*(.87f-.66f*(scrape*rejection)))*drive;
    }
    float recover(float x){
        const float bodyBand=body.lp(x,thump);
        float voiced=fizz.tick(bark.tick(weight.tick(x)));
        const float y=(voiced*(1.f+.20f*boost)+.68f*boost*bodyBand)*texture;
        // Put weight back into attacks after the clipping stages. Pull back
        // sustained low end to leave room for the following pick stroke.
        const float bassPart=palm.tick(y),presencePart=y-edgeBand.tick(y);
        if(impactMix<=0.f)return y;
        const float pulse=accent*accent;
        return y+impactMix*(y*(.95f*pulse-.25f)+bassPart*(.94f*pulse-.18f)
                            +presencePart*.23f*accent);
    }
};
struct ValveState {
    HeadStages stages;
    RazorResponse razor;
    One fuzzLP,preHP,bright,dc1,dc2,dc3,trim,roll,bite;
    float sag=0;
};
struct ValvePath {
    LeadInput lead;
    ModernLead modern;
    StrikeResponse strike;
    Filter stack[5];
    OutputVoice outputVoice;
    ValveState valves;
    HalfbandPair outer,inner;
};
struct Amp {
    ValvePath active,previous;
    One soloFuzz,soloBright,soloTone;
    One block,delHP,delLP;
    Filter lo,hi,graphic[9],inputBlock;
    Pitch shift,octaver;
    Line room,mod,echo;
    StudioRoom studio;
    float phaseMem[4]{};
    std::vector<float> history;
    int index=0;
};
class Engine {
    float sr=48000,env=0,gateGain=0,slow=0,rel=0,attack=0,gateClose=0;
    float phase=0,chorusPhase=0,echoSamples=0;
    float kDC=0,kHP=0,kLP=0;
    ModernLead emptyModern;
    RazorTiming razorTiming;
    StrikeTiming strikeTiming;
    StrikeResponse emptyStrike;
    LeadInput emptyLead;
    bool strikeEnabled=false,focused=false;
    StrikeResponse emptyFocused,emptyNativeStrike;
    bool modernEnabled=false,modernWasActive=false;
    float modernMix=0,modernStep=0;
    Head requestedHead=Head::Rift;
    struct ValveRate {
        HeadSettings head;
        bool strike=false,focused=false;
        float makeup=1;
        int multiplier=2;
        float dc=0,bite=0,roll=0,bright=0,sag=0,pre=0,trim=0,fuzz=0;
    } rateNow,rateBefore;
    int requestedRate=2,fadeLength=0,fadeLeft=0;
    Values v{};
    bool cold=true,open=false;
    bool echoOn=false,verbOn=false,chorusOn=false,roomOn=false;
    void discardEcho() noexcept {
        for(auto& a:amp){a.echo.discard();a.delHP=a.delLP={};}
    }
    void updateReturns(const Values& p) noexcept {
        // Use the switch, not the smoothed mix. A bypass can be shorter than
        // one delay period. Keep the outgoing fade, start the next send empty.
        const bool on=p[power]>.5f;
        const bool echo=on&&p[delay]>.5f,verb=on&&p[reverb]>.5f;
        const bool mod=on&&p[chorus]>.5f,room=on&&p[cabinet]>.5f&&p[space]>0;
        if(!cold){
            if(echo&&!echoOn)discardEcho();
            if(verb&&!verbOn)hall.discard();
            if(mod&&!chorusOn)for(auto& a:amp)a.mod.discard();
            if(room&&!roomOn)for(auto& a:amp)a.room.discard();
        }
        echoOn=echo;verbOn=verb;chorusOn=mod;roomOn=room;
    }
    Route route;
    bool bundle=true,custom=false;
    ExternalPath* external=nullptr;
    float balance=0;
    ValveRate solo;
    Amp amp[2];
    Verb hall;
    std::vector<float> speakers[12],kernel;
    MicPair mics;
    PowerSettings requestedPower;
    PowerCurve powerCurve;
    int length=0;
    float calibrated=0,ratio=1,preGain=0,outputGain=0,sens=0,stage=0,volume=0;
    float coeff(float hz){return 1-std::exp(-2*pi*hz/sr);}
    void configureRate(int multiplier,bool strike=false){
        // Original voicing assumes two valve ticks per host sample.
        const float scale=2.f/multiplier;
        rateNow.multiplier=multiplier;
        rateNow.strike=strike;rateNow.focused=focused||requestedHead==Head::Strike;
        rateNow.head.prepare(requestedHead,sr*multiplier);
        rateNow.dc=coeff(13*scale);rateNow.bite=coeff(4100*scale);
        rateNow.roll=coeff(5800*scale);rateNow.bright=coeff(315*scale);
        rateNow.sag=coeff(1.7f*scale);
    }
    void updateTone(ValveRate& k,int model){
        k.head.update(v,model);
        // Keep level compensation on the unboosted channel. A head change
        // then leaves the output knob near unity relative to the other presets.
        k.makeup=1;
        if(k.focused && model!=2){
            const float trim=model==0?(k.head.id==Head::Crown?16.f:10.f)
                                      :(k.head.id==Head::Crown?11.f:0.f);
            k.makeup=lin(trim*(1-v[boost])*std::clamp((8-v[gain])*.25f,0.f,1.f));
        }
        k.head.power=powerCurve;
        if(powerCurve.advanced && k.head.iron.rate>0)
            k.head.iron.setRecovery(requestedPower.studio.recovery);
        const float scale=1.f/k.multiplier;
        k.pre=coeff(scale*(model==2?138:model==1?76:40));
        k.trim=coeff(scale*(820+v[tone]*610));
        k.fuzz=coeff(scale*(750+v[fuzzTone]*570));
    }
    void update(const Values& p,int n,float trimDb){
        // A fresh bounce starts at the selected rate. Coalesce later requests
        // during a transition so neither audible lane is reset mid-fade.
        const bool updated=focused||requestedHead==Head::Strike;
        const bool useStrike=(updated||(strikeEnabled&&requestedHead==Head::Razor))
            &&(p[channel]==2.f||requestedHead==Head::Strike)
            && !(external&&external->hasModel) && !(route.skipped&(1<<Route::Amplifier));
        const bool switchingHead=requestedHead!=rateNow.head.id||useStrike!=rateNow.strike||updated!=rateNow.focused;
        if((requestedRate!=rateNow.multiplier || switchingHead) && !fadeLeft){
            if(!cold){
                rateBefore=rateNow;
                for(auto& a:amp){
                    a.previous=a.active;
                    // A quality change keeps the operating point. A head
                    // change keeps only the common input and pedal histories.
                    if(switchingHead){
                        // An inactive voice must never play a suspended note
                        // or envelope when the player switches back to it.
                        if(rateNow.strike||useStrike){
                            a.active.lead=emptyLead;
                            a.active.modern=emptyModern;
                        }
                        auto& state=a.active.valves;
                        const auto fuzz=state.fuzzLP,bright=state.bright,trim=state.trim;
                        state={};state.fuzzLP=fuzz;state.bright=bright;state.trim=trim;
                        for(auto& f:a.active.stack)f={};
                    }
                    a.active.outer={};a.active.inner={};
                }
                fadeLeft=fadeLength;
            }
            configureRate(requestedRate,useStrike);
            if(switchingHead)for(auto& a:amp){
                a.active.strike=requestedHead==Head::Strike?emptyNativeStrike:updated?emptyFocused:emptyStrike;
            }
        }
        const float k=cold?1:1-std::exp(-float(n)/(.009f*sr));
        for(int i=0;i<count;i++){
            const float target=std::isfinite(p[i])?std::clamp(p[i],spec[i].lo,spec[i].hi):spec[i].def;
            v[i]=(i==channel || i==cabType || i==transpose || std::abs(target-v[i])<.0001f)? target:mix(v[i],target,k);
        }
        if(requestedHead==Head::Strike)v[channel]=2;
        updateReturns(p);
        if(cold)modernMix=modernEnabled?1.f:0.f;
        if(cold)echoSamples=sr*v[timeMs]*.001f;
        cold=false;
        ratio=std::exp2(v[transpose]/12);
        // Calibration is independent of the preset and the manual Input knob.
        // Match the existing control smoothing. Bypass retains the original DI.
        calibrated=std::abs(trimDb-calibrated)<.0001f?trimDb:mix(calibrated,trimDb,k);
        preGain=lin(v[input]+calibrated);outputGain=lin(v[output]);
        sens=v[gate]<=-89.99f?0:lin(v[gate]);
        const int model=int(v[channel]);
        const bool runModern=model==2 && (modernEnabled||modernMix>0)
            && !(external&&external->hasModel) && !(route.skipped&(1<<Route::Amplifier));
        if(modernWasActive&&!runModern){
            // Do not play a frozen low-string tail after a bypass or channel change.
            for(auto& a:amp)a.active.modern=a.previous.modern=emptyModern;
        }
        modernWasActive=runModern;
        stage=lin((model==0?-5.f:model==1?4.f:15.4f)+v[gain]*(model==0?2.45f:2.9f));
        volume=.34f*std::pow(v[master]*.16f,1.35f)*(model==0?2.16f:1.f);
        const bool ironWasOn=powerCurve.advanced;
        powerCurve.update(requestedPower,k);
        if(ironWasOn&&!powerCurve.advanced){
            for(auto& a:amp){
                a.active.valves.stages.response.circuit={};
                a.previous.valves.stages.response.circuit={};
            }
        }
        updateTone(rateNow,model);
        if(!bundle){solo.multiplier=1;solo.bright=coeff(630);updateTone(solo,model);}
        if(fadeLeft)updateTone(rateBefore,model);
        for(auto& a:amp)a.studio.update(requestedPower.studio,k);
        mics.update(requestedPower,int(v[cabType]),v[mic],sr,n,speakers,kernel);
        for(auto& a:amp){
            a.active.outputVoice.configure(powerCurve,sr,int(rateNow.head.id));
            if(fadeLeft)a.previous.outputVoice.configure(powerCurve,sr,int(rateBefore.head.id));
            if(rateNow.head.id==Head::Strike)a.active.strike.contour.set(p);
            voiceStack(a.active.stack,rateNow.head.id,sr,v,model);
            if(fadeLeft)voiceStack(a.previous.stack,rateBefore.head.id,sr,v,model);
            a.lo.design(sr,v[lowCut],.705f,0,-1);a.hi.design(sr,v[highCut],.705f,0,1);
            for(int b=0;b<9;b++)a.graphic[b].design(sr,eqFreq[b],1.28f,v[band0+b]*v[eq]);
        }
        hall.update(sr,v[decay],v[damp]);
    }
    float valves(ValveState& a,float x,const ValveRate& k){
        if(bundle){
            const float f=a.fuzzLP.lp(sat(x*(12+v[fuzzAmount]*13))*.55f,k.fuzz);
            x=mix(x,f,v[fuzz]);
            const float boostIn=a.bright.hp(x,k.bright);
            const float od=a.trim.lp(sat((boostIn+.17f*x)*(2+v[drive]*1.65f)),k.trim)*(.18f+.13f*v[level]);
            x=mix(x,od,v[boost]);
        }
        const int model=int(v[channel]);
        if(k.head.id!=Head::Rift)return a.stages.tick(x,k.head,model,v[master]);
        float u=a.preHP.hp(x,k.pre)*stage;
        u=a.dc1.hp(sat(u+.13f)-sat(.13f),k.dc);
        u=a.bite.lp(u,k.bite);
        const float clip=a.dc2.hp(sat(u*(model==2?3.5f:2.0f)-.23f)+sat(.23f),k.pre);
        const float clip2=a.dc3.hp(sat(clip*2.35f+.16f)-sat(.16f),k.dc);
        u=model==0?u:(model==1?.88f*clip+.12f*u:.82f*clip2+.18f*clip);
        a.sag+=k.sag*(std::abs(u)-a.sag);
        if(k.head.power.modified)
            return a.roll.lp(a.stages.response.tick(u*(.85f+.11f*v[master]),std::abs(u),a.sag,
                 .38f,k.head.power,k.head.quick,k.head.slow,k.head.iron),k.roll);
        return a.roll.lp(sat(u*(.85f+.11f*v[master])/(1+.38f*a.sag)),k.roll);
    }
    float runValves(ValvePath& path,float x,const ValveRate& k){
        auto tick=[&](float u){return valves(path.valves,u,k);};
        if(k.multiplier==1)return tick(x);
        if(k.multiplier==2)return path.outer.tick(x,tick);
        return path.outer.tick(x,[&](float u){return path.inner.tick(u,tick);});
    }
    float amplify(ValvePath& path,float x,const ValveRate& k){
        const bool lead=int(v[channel])==2;
        if(lead&&k.strike){
            x=path.strike.shape(x,strikeTiming,v,k.focused);
            if(k.focused){
                // Balance drive into each distinct valve chain, not the dry DI,
                // external models, gate detector or clean/crunch channels.
                const float push=k.head.id==Head::Rift?1.15f:k.head.id==Head::Crown?1.38f:
                                 k.head.id==Head::Caldera?1.65f:k.head.id==Head::Forge?1.85f:2.55f;
                x*=push;
            }
            x=path.strike.recover(runValves(path,x,k),v,k.focused);
            if(k.head.id==Head::Strike){
                auto& s=path.strike;
                x=path.stack[1].tick(path.stack[0].tick(x));
                x=s.contour.tick(x,strikeTiming,s.bass,s.body,s.hit);
                x=path.stack[4].tick(x);
            }else for(auto& b:path.stack)x=b.tick(x);
            return path.outputVoice.tick(x);
        }
        const float transient=lead&&k.head.id==Head::Razor?
            path.valves.razor.gainFor(x,razorTiming,v):1.f;
        if(lead){
            const auto original=path.lead.shape(x,v);
            x=modernMix>0?mix(original,path.modern.shape(x,v),modernMix):original;
        }
        x=runValves(path,x,k);
        if(lead){
            const auto original=path.lead.recover(x);
            x=modernMix>0?mix(original,path.modern.recover(x,v),modernMix):original;
        }
        for(auto& b:path.stack)x=b.tick(x);
        return path.outputVoice.tick(x*transient)*k.makeup;
    }
    float cabinetBlock(Amp& a,float x,int c){
        float sum=0;
        if(external&&external->hasCab)sum=external->cabinetSignal(x,c,.1f*v[mic],balance);
        else{
            if(--a.index<0)a.index=length-1;
            float* h=a.history.data()+a.index;
            h[0]=h[length]=x;
            #if defined(__clang__)
            #pragma clang loop vectorize(enable) interleave(enable)
            #endif
            for(int i=0;i<length;i++)sum+=kernel[i]*h[i];
        }
        sum=a.hi.tick(a.lo.tick(sum));
        const float refl=.27f*a.room.tap(sr*(c?.0129f:.0095f))-.18f*a.room.tap(sr*(c?.0182f:.022f))+.12f*a.room.tap(sr*(c?.0312f:.0281f));
        a.room.push(sum);
        if(a.studio.enabled())sum+=a.studio.tick(sum);
        x=mix(x,sum+v[space]*.1f*refl,v[cabinet]);
        return x;
    }
    float nativeAmp(Amp& a,float x){
        const float y=amplify(a.active,x,rateNow);
        if(fadeLeft){
            const float old=amplify(a.previous,x,rateBefore);
            const float t=float(fadeLength-fadeLeft)/float(fadeLength-1);
            x=mix(old,y,t*t*(3.f-2.f*t));
        }else x=y;
        x=a.block.hp(x,2*kDC)*volume;
        return x;
    }
    float modulation(Amp& a,float x,float modWave){
        float shifted=a.mod.tap(sr*(.012f+.0036f*modWave));
        a.mod.push(x);
        return mix(x,shifted,v[chorus]*v[chorusMix]*.065f);
    }
    void echoPair(float& y,float& z){
        echoSamples+=slow*(sr*.001f*v[timeMs]-echoSamples);
        if(v[delay]==0)return;
        float d[2];
        for(int c=0;c<2;c++){
            auto& a=amp[c];d[c]=a.delLP.lp(a.delHP.hp(a.echo.tap(echoSamples),kHP),kLP);
        }
        const float fb=.086f*v[feedback];
        amp[0].echo.push(v[delay]*sat(.95f*y+fb*d[1]));
        amp[1].echo.push(v[delay]*sat(.56f*z+fb*d[0]));
        y+=d[0]*v[delay]*v[delayMix]*.1f;
        z+=d[1]*v[delay]*v[delayMix]*.1f;
    }
    void reverbPair(float& y,float& z){
        if(v[reverb]!=0)hall.tick(y,z,v[reverb]*v[verbMix]*.1f);
    }
    void runGate(float peak){
        env=std::max(peak,env*rel);
        open=env>=sens*(open?.55f:1.f);
        gateGain+=((open?1.f:0.f)-gateGain)*(open?attack:gateClose);
    }
    float insert(int id,Amp& a,float x,int c,float apCoef,float modWave){
        switch(id){
            case Route::Gate: return x*gateGain;
            case Route::Shift: return a.shift.tick(x,ratio);
            case Route::Octave:return mix(x,a.octaver.tick(x,.5f),v[oct]*v[octaveMix]*.1f);
            case Route::Phaser:{
                float ph=x;
                for(auto& z:a.phaseMem){float y=apCoef*ph+z;z=ph-apCoef*y;ph=y;}
                return mix(x,ph,v[phaser]*v[phaseMix]*.09f);
            }
            case Route::Fuzz:{
                if(bundle)return x;
                const float f=a.soloFuzz.lp(sat(x*(12+v[fuzzAmount]*13))*.55f,solo.fuzz);
                return mix(x,f,v[fuzz]);
            }
            case Route::Drive:{
                if(bundle)return x;
                float high=a.soloBright.hp(x,solo.bright);
                float y=a.soloTone.lp(sat((high+.17f*x)*(2+v[drive]*1.65f)),solo.trim)*(.18f+.13f*v[level]);
                return mix(x,y,v[boost]);
            }
            case Route::Amplifier:return external&&external->hasModel?external->model(x,c):nativeAmp(a,x);
            case Route::Cabinet:return cabinetBlock(a,x,c);
            case Route::Equalizer:for(auto& filter:a.graphic)x=filter.tick(x);return x;
            case Route::Chorus:return modulation(a,x,modWave);
            default:return x;
        }
    }
    float path(Amp& a,float x,int c,float apCoef,float modWave){
        x=a.shift.tick(a.inputBlock.tick(x*preGain)*gateGain,ratio);
        x=insert(Route::Octave,a,x,c,apCoef,modWave);
        x=insert(Route::Phaser,a,x,c,apCoef,modWave);
        x=nativeAmp(a,x);
        x=cabinetBlock(a,x,c);
        for(auto& b:a.graphic)x=b.tick(x);
        return modulation(a,x,modWave);
    }
public:
    // Call at the block boundary on the audio thread. The octave pedal retains
    // the original two-head shifter regardless of the transpose mode.
    void discardTails() noexcept {
        discardEcho();hall.discard();
        for(auto& a:amp){
            a.shift.discard();a.octaver.discard();a.mod.discard();a.room.discard();
            a.studio.discard();
        }
    }
    void setLowTune(bool enabled) noexcept {
        for(auto& a:amp)a.shift.lowTune=enabled;
    }
    void prepare(double rate){
        *this=Engine{};
        sr=std::clamp(float(rate),8000.f,384000.f);
        length=(int(std::ceil(384*sr/48000))+7)&~7;
        kernel.resize(length);mics.prepare(length);
        // Band-limited resampling is confined to prepareToPlay.
        const double factor=48000./sr, scale=std::min(1.,1./factor);
        for(int m=0;m<12;m++){
            const float* original=m<6?impulses[m]:powerImpulses[m-6];
            speakers[m].resize(length);
            for(int i=0;i<length;i++){
                double acc=0,x=i*factor;
                for(int j=std::max(0,int(x)-20);j<=std::min(383,int(x)+20);j++){
                    double t=x-j,u=pi*scale*t;
                    acc+=original[j]*(std::abs(u)<1e-8?1:std::sin(u)/u)*(.5+.5*std::cos(pi*t/21));
                }
                speakers[m][i]=float(acc*factor*scale);
            }
        }
        emptyModern.prepare(sr);
        razorTiming.prepare(sr);
        strikeTiming.prepare(sr);emptyStrike.prepare(sr);emptyFocused.prepare(sr,true);emptyLead.prepare(sr);
        emptyNativeStrike.prepareStrike(sr);
        for(auto& a:amp){
            a.shift.prepare(sr);a.octaver.prepare(sr);a.room.size(int(sr*.04f));a.mod.size(int(sr*.03f));a.echo.size(int(sr*1.21f));
            a.active.strike=emptyStrike;
            a.active.modern=emptyModern;a.active.lead=emptyLead;a.history.assign(length*2,0);a.inputBlock.design(sr,28,.707f,0,-1);
        }
        for(int c=0;c<2;++c)amp[c].studio.prepare(sr,c);
        hall.prepare(sr);
        slow=coeff(4);rel=std::exp(-1.f/(.026f*sr));attack=coeff(480);gateClose=coeff(8);
        kDC=coeff(13);kHP=coeff(125);kLP=coeff(5400);
        modernStep=1.f/(sr*.009f);
        fadeLength=int(std::round(.006f*sr));
        configureRate(2);
    }
    // Audio thread, before process(). Repeated calls at block boundaries are safe.
    void setPower(PowerSettings settings) noexcept {
        settings.validate();requestedPower=settings;
    }
    void setModern(bool enabled) noexcept{modernEnabled=enabled;}
    bool modern()const noexcept{return modernEnabled;}
    void setFocused(bool enabled) noexcept{focused=enabled;}
    bool isFocused()const noexcept{return focused;}
    void setStrike(bool enabled) noexcept{strikeEnabled=enabled;}
    void setHead(int index) noexcept {
        requestedHead=index>=0&&index<headCount?Head(index):Head::Rift;
    }
    void setQuality(int multiplier) noexcept {
        requestedRate=multiplier==1||multiplier==4?multiplier:2;
    }
    void setRoute(Route r,ExternalPath* pathPtr,float amount) noexcept{
        const auto next=r.advanced&&r.valid()?r:Route{};
        if((next.skipped^route.skipped)&(1<<Route::Shift))
            for(auto& a:amp)a.shift.discard();
        route=next;
        external=pathPtr;
        balance=amount;
        const bool model=external&&external->hasModel;
        custom=model||route.order!=Route::standard||route.skipped;
        // The unmodified pedal pair shares the native amp oversampler. If
        // separated, the pedals run exactly once at their chosen positions.
        bundle=false;
        if(!model&&!(route.skipped&(1<<Route::Amplifier))){
            for(int i=2;i<12;i++)if(route.order[i]==Route::Amplifier)
                bundle=route.order[i-2]==Route::Fuzz&&route.order[i-1]==Route::Drive;
        }
    }
    // Free routing schedules each circuit once over a small stereo span.
    // Keep filters, envelopes and oscillator state in their original engine.
    // Global input gain and the output guard belong to the graph boundaries.
    void beginSpan(const Values& target,int n,float trimDb,ExternalPath* pathPtr,float amount,bool paired){
        external=pathPtr;balance=amount;route={};bundle=paired;
        update(target,n,trimDb);
    }
    void enterSpan(float* l,float* r,int n)noexcept{
        for(int i=0;i<n;++i){
            l[i]=amp[0].inputBlock.tick(l[i]*preGain);
            r[i]=amp[1].inputBlock.tick(r[i]*preGain);
        }
    }
    float leaveSpan(float x)const noexcept{
        if(!std::isfinite(x))return 0;
        const float t=std::abs(x*outputGain);
        return std::copysign(t<.8f?t:.8f+.17f*sat((t-.8f)/.17f),x);
    }
    void renderNode(int id,float* l,float* r,int n)noexcept{
        for(int i=0;i<n;++i){
            if(id==Route::Delay){echoPair(l[i],r[i]);continue;}
            if(id==Route::Reverb){reverbPair(l[i],r[i]);continue;}
            if(id==Route::Gate)runGate(std::max(std::abs(l[i]),std::abs(r[i])));
            float ph=0,wave=0;
            if(id==Route::Phaser){
                phase+=v[phaseSpeed]/sr;if(phase>=1)phase-=1;
                const float hz=260*std::exp2(1.65f*(1+std::sin(phase*2*pi)));
                const float g=std::tan(pi*std::min(.41f,hz/sr));ph=(g-1)/(g+1);
            }
            if(id==Route::Chorus){
                chorusPhase+=v[chorusRate]/sr;if(chorusPhase>=1)chorusPhase-=1;
                wave=std::sin(chorusPhase*2*pi);
            }
            if(id==Route::Amplifier){
                modernMix=std::clamp(modernMix+(modernEnabled?modernStep:-modernStep),0.f,1.f);
            }
            l[i]=insert(id,amp[0],l[i],0,ph,wave);
            r[i]=insert(id,amp[1],r[i],1,ph,-wave);
            if(id==Route::Amplifier&&fadeLeft)--fadeLeft;
        }
    }
    void process(float* left,float* right,int frames,const Values& target,bool monoIn=false,float trimDb=0){
        if(!left || length==0)return;
        for(int start=0;start<frames;start+=64){
            const int n=std::min(64,frames-start);
            update(target,n,trimDb);
            for(int i=start;i<start+n;++i){
                if(modernEnabled)modernMix=std::min(1.f,modernMix+modernStep);
                else modernMix=std::max(0.f,modernMix-modernStep);
                const float l=std::isfinite(left[i])?std::clamp(left[i],-16.f,16.f):0.f;
                const float r=right&&!monoIn?(std::isfinite(right[i])?std::clamp(right[i],-16.f,16.f):0.f):l;
                const float peak=std::max(std::abs(l),std::abs(r))*preGain;
                if(!custom)runGate(peak);
                phase+=v[phaseSpeed]/sr;if(phase>=1)phase-=1;
                chorusPhase+=v[chorusRate]/sr;if(chorusPhase>=1)chorusPhase-=1;
                const float hz=260*std::exp2(1.65f*(1+std::sin(phase*2*pi)));
                const float g=std::tan(pi*std::min(.41f,hz/sr)),ph=(g-1)/(g+1);
                const float modWave=std::sin(chorusPhase*2*pi);
                float y,z;
                if(!custom){
                    y=path(amp[0],l,0,ph,modWave);z=path(amp[1],r,1,ph,-modWave);
                    echoPair(y,z);
                    reverbPair(y,z);
                }else{
                    y=amp[0].inputBlock.tick(l*preGain);
                    z=amp[1].inputBlock.tick(r*preGain);
                    for(int id:route.order){
                        if(route.skipped&(1<<id))continue;
                        if(id==Route::Delay){echoPair(y,z);continue;}
                        if(id==Route::Reverb){reverbPair(y,z);continue;}
                        if(id==Route::Gate)runGate(route.order[0]==id?peak:std::max(std::abs(y),std::abs(z)));
                        y=insert(id,amp[0],y,0,ph,modWave);
                        z=insert(id,amp[1],z,1,ph,-modWave);
                    }
                }
                if(fadeLeft)--fadeLeft;
                auto finish=[this](float x,float dry){
                    float t=std::abs(x*outputGain);
                    const float limited=t<.8f?t:.8f+.17f*sat((t-.8f)/.17f);
                    return mix(dry,std::copysign(limited,x),v[power]);
                };
                if(right){left[i]=finish(y,l);right[i]=finish(z,r);}
                else left[i]=finish(.5f*(y+z),l);
            }
        }
    }
};
}
