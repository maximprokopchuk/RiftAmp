#pragma once
#include "StudioRoom.h"
#include <vector>

namespace rift {
// Stored independently of the 0.15 parameter array. Factory settings preserve
// the operating point of each of the native circuits.
struct PowerSettings {
    int tube=0,voice=0;
    float sag=5,bias=5,resonance=5,response=5;
    float dynamicPosition=28,ribbonPosition=62,dynamicDistance=2,ribbonDistance=2;
    StudioSettings studio{};
    static constexpr const char* tubes[]={"Stock","EL34","6L6","KT88"};
    static constexpr const char* voices[]={"Follow CAB","Cinder 4x12","Basalt 4x12","Aurora 2x12"};
    void validate() noexcept {
        studio.validate();
        if(tube<0||tube>3)tube=0;
        if(voice<0||voice>3)voice=0;
        auto protect=[](float v,float lo,float hi,float fallback){
            return std::isfinite(v)?std::clamp(v,lo,hi):fallback;
        };
        for(auto* v:{&sag,&bias,&resonance,&response})*v=protect(*v,0,10,5);
        dynamicPosition=protect(dynamicPosition,0,100,28);
        ribbonPosition=protect(ribbonPosition,0,100,62);
        dynamicDistance=protect(dynamicDistance,2,40,2);
        ribbonDistance=protect(ribbonDistance,2,40,2);
    }
    bool sameMics(const PowerSettings& b)const noexcept {
        return studio.micA==b.studio.micA && studio.micB==b.studio.micB &&
               voice==b.voice && dynamicPosition==b.dynamicPosition && ribbonPosition==b.ribbonPosition &&
               dynamicDistance==b.dynamicDistance && ribbonDistance==b.ribbonDistance;
    }
};

// The tube families are original response curves. The drive ratio changes
// available headroom. The bias term breaks the symmetry of the transfer,
// with its idle value subtracted so that silent inputs stay silent.
struct PowerCurve {
    float drive=1,offset=0,idle=0,level=1,load=1,touch=0;
    float resonanceDb=0,edgeDb=0,bodyDb=0;
    float grid=0,supply=0,iron=0;
    bool modified=false,advanced=false;
    void update(const PowerSettings& t,float k) noexcept {
        constexpr float gain[]={1.f,1.31f,.92f,.72f};
        constexpr float asymmetry[]={0.f,.13f,-.085f,.045f};
        constexpr float stress[]={1.f,1.19f,.86f,.69f};
        constexpr float edge[]={0.f,3.8f,-2.f,.9f};
        constexpr float body[]={0.f,-1.15f,1.6f,1.1f};
        auto smooth=[k](float& a,float b){a=k==1 || std::abs(a-b)<.00001f?b:mix(a,b,k);};
        smooth(drive,gain[t.tube]);
        smooth(offset,asymmetry[t.tube]+(t.bias-5)*.11f);
        smooth(load,t.sag*.2f*stress[t.tube]);
        smooth(touch,(t.response-5)*.2f);
        smooth(resonanceDb,(t.resonance-5)*1.48f);
        smooth(edgeDb,edge[t.tube]);smooth(bodyDb,body[t.tube]);
        idle=sat(offset);
        level=(1.f+.42f*offset*offset)/std::sqrt(drive);
        smooth(grid,.01f*t.studio.grid);smooth(supply,.01f*t.studio.supply);
        smooth(iron,.01f*t.studio.iron);
        advanced=grid!=0||supply!=0||iron!=0;
        modified=advanced||drive!=1.f||offset!=0.f||load!=1.f||touch!=0.f;
    }
};
// Per-head output characteristics at the internal (oversampled) valve rate.
// Grid time constants and plate loading are independent of the legacy Sag.
struct IronModel {
    float knee=0,gridAttack=0,gridRelease=0,draw=0,recovery=0,drop=0;
    float flux=0,eddy=0,strength=0,rate=0,recoveryMs=0;
    void prepare(int head,float sampleRate) noexcept {
        struct Circuit {float knee,blocking,attack,drop,frequency,drive;};
        constexpr Circuit circuits[]={
            {.43f,36,4.0f,.59f,114,3.8f}, // RIFT
            {.32f,48,5.6f,.68f,131,4.5f}, // Crown
            {.48f,61,9.0f,.77f, 93,4.1f}, // Caldera
            {.41f,22,2.1f,.46f,128,3.2f}, // Forge
            {.53f,31,3.2f,.53f, 86,2.9f}, // Summit
            {.48f,13,1.1f,.27f,113,2.7f}, // Razor
            {.50f,12,1.0f,.26f,116,2.7f}  // Strike
        };
        auto& c=circuits[head];
        rate=sampleRate;recoveryMs=0;
        auto ms=[&](float t){return -std::expm1(-1000.f/(rate*t));};
        knee=c.knee;gridAttack=ms(.55f);gridRelease=ms(c.blocking);
        draw=ms(c.attack);drop=c.drop;
        flux=-std::expm1(-2*pi*c.frequency/rate);
        eddy=-std::expm1(-2*pi*.56f*c.frequency/rate);
        strength=c.drive;
    }
    void setRecovery(float millis) noexcept {
        if(millis!=recoveryMs){
            recoveryMs=millis;
            recovery=-std::expm1(-1000.f/(rate*millis));
        }
    }
};

struct IronStage {
    float charge=0,deficit=0;
    One primary,secondary;
    float tick(float x,const PowerCurve& p,const IronModel& c) noexcept {
        // Positive grid current charges the coupling capacitor near the
        // peaks. Its residual charge changes bias on the following notes.
        const float peak=std::max(0.f,std::abs(x)-c.knee);
        const float current=peak/(.58f+peak);
        charge+=(current-charge)*(current>charge?c.gridAttack:c.gridRelease);
        const float bias=p.offset-p.grid*(.08f+.53f*charge);
        x*=1.f+p.grid*(.58f-.59f*charge);
        // Plate dissipation draws from a reservoir with independent drain
        // and recharge times. A depleted reservoir reduces usable voltage.
        const float power=x*x;
        const float demand=power/(power+.41f);
        deficit+=(demand-deficit)*(demand>deficit?c.draw:c.recovery);
        const float volts=1.f-c.drop*p.supply*deficit;
        const float y=(sat(x*(1.f+.17f*(1.f-volts))+bias)-sat(bias))*p.level*volts;
        // A leaky integrator estimates core flux. The second pole adds a
        // lagging component. Only the nonlinear difference is mixed back,
        // keeping clean treble while the core rounds off bass transients.
        const float field=primary.lp(y,c.flux);
        const float flux=field+.22f*(field-secondary.lp(field,c.eddy));
        return y+.78f*p.iron*(sat(c.strength*flux)/c.strength-flux);
    }
};
struct PowerEnvelope {
    IronStage circuit;
    float quick=0,slow=0;
    float tick(float x,float draw,float supply,float stress,const PowerCurve& p,
               float attack,float release,const IronModel& model) noexcept {
        // The two rectifiers discriminate a new pick from sustained drive.
        quick+=(draw-quick)*(draw>quick?attack:release);
        slow+=(draw-slow)*release;
        float attackGain=1+p.touch*.68f*std::clamp((quick-slow)/(.075f+quick),-1.f,1.f);
        float signal=x*p.drive*attackGain/(1+stress*p.load*supply);
        if(p.advanced)return circuit.tick(signal,p,model);
        return (sat(signal+p.offset)-p.idle)*p.level;
    }
};
struct OutputVoice {
    Filter cone,edge,body;
    bool engaged=false;
    void configure(const PowerCurve& p,float rate,int model) noexcept {
        if(p.resonanceDb==0 && p.edgeDb==0 && p.bodyDb==0){
            if(engaged)*this={};
            return;
        }
        constexpr float peaks[]={96,111,85,104,89,102,105};
        cone.design(rate,peaks[model],1.28f,p.resonanceDb);
        edge.design(rate,1870,.81f,p.edgeDb);
        body.design(rate,220,.72f,p.bodyDb);
        engaged=true;
    }
    float tick(float x) noexcept {
        return engaged?edge.tick(body.tick(cone.tick(x))):x;
    }
};

// A separate, preallocated kernel per virtual mic retains each mic's original
// phase and frequency response. The extra travel time is relative to the 2 cm
// factory position. Air speed is 343 m/s. Changing the blend remains cheap.
class MicPair {
    struct Capsule {
        std::vector<float> work,next;
        void prepare(int size){work.resize(size);next.resize(size);}
        void design(const std::vector<float>& base,float sr,float position,float cm,int model){
            const bool ribbon=model==1;
            const float edge=(position-(ribbon?62.f:28.f))*.01f;
            if(model<2 && edge==0 && cm==2){
                std::copy(base.begin(),base.end(),next.begin());
                return;
            }
            const float extra=cm-2,delay=sr*extra/34300.f;
            const int whole=int(delay);
            const float frac=delay-whole,dist=extra/38.f;
            // Dust cap to surround reduces upper-mid directivity. The low
            // shelf models proximity loss, more pronounced on the ribbon.
            const float tilt=std::clamp(-1.14f*edge-.27f*dist,-.91f,.74f);
            const float weight=(ribbon?-.73f:-.51f)*(1.f-std::exp(-.10f*extra))+.26f*edge;
            const float kHigh=1-std::exp(-2*pi*(ribbon?1660.f:2130.f)/sr);
            const float kLow=1-std::exp(-2*pi*(ribbon?354.f:244.f)/sr);
            const float gain=lin(-1.35f*dist);
            float previous=0;
            One low,upper;
            // Both extended voicings start from the dynamic IR. A condenser
            // has a brighter diaphragm resonance. The broadcast dynamic has
            // a low-mid push and a damped high end.
            Filter presence,body;
            if(model>1){
                presence.design(sr,model==2?5300.f:3750.f,.85f,model==2?4.f:-4.8f);
                body.design(sr,model==2?330.f:190.f,.9f,model==2?-1.5f:2.7f);
            }
            for(int i=0;i<int(base.size());++i){
                const float v=i<whole?0.f:base[i-whole];
                float x=mix(v,previous,frac);previous=v;
                if(model>1)x=body.tick(presence.tick(x));
                next[i]=gain*(x+weight*low.lp(x,kLow)+tilt*upper.hp(x,kHigh));
            }
        }
    } capsule[2];
    PowerSettings last;
    int previous=-1,remaining=0;
    float previousBlend=-1;
public:
    void prepare(int size){for(auto& c:capsule)c.prepare(size);}
    void update(const PowerSettings& s,int cab,float blend,float rate,int n,
                const std::vector<float>* speakers,std::vector<float>& kernel){
        const int chosen=s.voice?2+s.voice:cab;
        const bool changed=!s.sameMics(last);
        if(changed || chosen!=previous){
            capsule[0].design(speakers[chosen*2+(s.studio.micA==1)],rate,s.dynamicPosition,s.dynamicDistance,s.studio.micA);
            capsule[1].design(speakers[chosen*2+(s.studio.micB==1)],rate,s.ribbonPosition,s.ribbonDistance,s.studio.micB);
            remaining=previous<0||(!changed&&s.sameMics(PowerSettings{}))?n:int(.012f*rate);
            previous=chosen;last=s;
        }
        if(!remaining && previousBlend==blend)return;
        if(remaining>0){
            const float k=std::min(1.f,float(n)/remaining);
            for(auto& c:capsule){
                if(k==1.f)std::copy(c.next.begin(),c.next.end(),c.work.begin());
                else for(std::size_t j=0;j<c.work.size();++j)c.work[j]=mix(c.work[j],c.next[j],k);
            }
            remaining=std::max(0,remaining-n);
        }
        for(std::size_t i=0;i<kernel.size();++i)
            kernel[i]=mix(capsule[0].work[i],capsule[1].work[i],.1f*blend);
        previousBlend=blend;
    }
};
}
