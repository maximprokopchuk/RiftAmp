#pragma once
#include "AudioMath.h"
#include <vector>

namespace rift {
struct StudioSettings {
    int micA=0,micB=1;
    float early=0,size=5,ambience=0,damping=45;
    float grid=0,supply=0,recovery=90,iron=0;
    static constexpr const char* mics[]={"Dynamic","Ribbon","Condenser","Broadcast"};
    void validate() noexcept {
        if(micA<0||micA>3)micA=0;
        if(micB<0||micB>3)micB=1;
        auto limit=[](float x,float a,float b,float fallback){
            return std::isfinite(x)?std::clamp(x,a,b):fallback;
        };
        early=limit(early,0,100,0);size=limit(size,2,14,5);
        ambience=limit(ambience,0,100,0);damping=limit(damping,0,100,45);
        grid=limit(grid,0,100,0);supply=limit(supply,0,100,0);
        recovery=limit(recovery,20,300,90);iron=limit(iron,0,100,0);
    }
};

// One set of image paths per ear, feeding an orthogonal four-line diffusor.
// Times are relative to the direct mic. There is no delay on the dry path.
class StudioRoom {
    struct Ring {
        std::vector<float> data;
        int pos=0,filled=0;
        void prepare(int n){data.assign(n+2,0.f);filled=pos=0;}
        void write(float value) noexcept {
            data[pos]=value;
            if(++pos==int(data.size()))pos=0;
            if(filled<int(data.size()))++filled;
        }
        float read(float delay)const noexcept {
            const int d=int(delay);
            if(d>filled)return 0;
            int a=pos-d;if(a<0)a+=int(data.size());
            const int b=a?a-1:int(data.size())-1;
            return mix(data[a],d<filled?data[b]:0.f,delay-d);
        }
    } direct,diffuse[4];
    struct Paths {
        float size=0,arrival[8]{},loop[4]{},feedback[4]{};
        void set(float metres,float rate,int side) noexcept {
            size=metres;
            constexpr float distance[2][8]={{.39f,.66f,.84f,1.08f,1.21f,1.45f,1.68f,1.97f},
                                           {.48f,.59f,.93f,1.01f,1.32f,1.53f,1.81f,1.92f}};
            for(int j=0;j<8;++j)arrival[j]=rate*(.001f+distance[side][j]*metres/343.f);
            for(int j=0;j<4;++j){
                const float seconds=.007f+.0017f*j+(.91f+.19f*j+.04f*side)*metres/343.f;
                loop[j]=seconds*rate;
                feedback[j]=std::exp(-6.908f*seconds/(.18f+.061f*metres));
            }
        }
    } old,current;
    One bass,treble,loss[4];
    int side=0;
    float sr=0,transition=1,step=0,early=0,tail=0,lp=0,hp=0;
    bool active=false;
    void silence() noexcept {
        direct.filled=0;bass=treble={};
        for(int i=0;i<4;i++){diffuse[i].filled=0;loss[i]={};}
        active=false;
    }
public:
    void prepare(float rate,int channel){
        sr=rate;side=channel;
        direct.prepare(int(.086f*sr));
        for(auto& d:diffuse)d.prepare(int(.079f*sr));
        step=1.f/(.032f*sr);
        hp=1-std::exp(-2*pi*94.f/sr);
        early=tail=0;silence();
    }
    void update(const StudioSettings& s,float k) noexcept {
        auto smooth=[k](float& x,float target){x=std::abs(target-x)<.00001f?target:mix(x,target,k);};
        smooth(early,.01f*s.early);smooth(tail,.01f*s.ambience);
        if(early==0 && tail==0){if(active)silence();return;}
        const float cutoff=12600.f*std::exp2(-s.damping*.035f);
        const float filter=1-std::exp(-2*pi*cutoff/sr);
        if(!active){
            current.set(s.size,sr,side);active=true;transition=1;lp=filter;
        }else{
            smooth(lp,filter);
            // Coalesce a drag until both read positions have crossfaded.
            if(s.size!=current.size && transition>=1){
                old=current;current.set(s.size,sr,side);transition=0;
            }
        }
    }
    void discard() noexcept {silence();}
    bool enabled()const noexcept{return active;}
    float tick(float x) noexcept {
        if(!active)return 0;
        auto tap=[this](const Ring& d,float a,float b){
            return transition>=1?d.read(b):mix(d.read(a),d.read(b),transition);
        };
        constexpr float weight[]={.48f,.36f,-.27f,.24f,-.19f,.17f,.13f,-.10f};
        float reflections=0;
        for(int j=0;j<8;++j)
            reflections+=weight[j]*tap(direct,old.arrival[j],current.arrival[j]);
        direct.write(treble.lp(bass.hp(x,hp),lp));
        float w[4],sum=0;
        for(int j=0;j<4;++j){
            w[j]=loss[j].lp(tap(diffuse[j],old.loop[j],current.loop[j]),lp);
            sum+=w[j];
        }
        for(int j=0;j<4;++j){
            const float decay=mix(old.feedback[j],current.feedback[j],transition);
            diffuse[j].write((j%2?-.46f:.46f)*reflections+decay*(w[j]-.5f*sum));
        }
        transition=std::min(1.f,transition+step);
        return early*reflections+tail*.78f*(w[0]+w[1]-w[2]-w[3]);
    }
};
}
