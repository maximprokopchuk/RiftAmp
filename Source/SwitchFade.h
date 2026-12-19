#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include "Parameters.h"

namespace rift {
// Suppress discontinuities after discrete changes. Host audio is never held
// back. A short cubic bridge begins at the last rendered sample, then hands
// control to the incoming signal. No lookahead, no duplicate processing path.
class SwitchFade {
    std::atomic<unsigned> revision{0},writers{0};
    unsigned rendered=0,board=0;
    int length=1,remaining=0;
    float last[2]{},anchor[2]{};
    bool cold=true;
    std::uint64_t order=0;
    float model=0,cab=0,shift=0;
public:
    // Group many host parameters into one audible preset change. The callback
    // can continue with its last good control frame if a UI write overlaps it.
    class Edit {
        SwitchFade& owner;
    public:
        explicit Edit(SwitchFade& s)noexcept:owner(s){++owner.writers;}
        Edit(const Edit&)=delete;
        Edit& operator=(const Edit&)=delete;
        ~Edit(){++owner.revision;--owner.writers;}
    };
    unsigned epoch()const noexcept{return revision.load();}
    bool editing()const noexcept{return writers.load()!=0;}
    void prepare(double rate)noexcept{
        cold=true;remaining=0;
        if(!std::isfinite(rate))rate=48000.;
        length=std::max(2,int(std::lround(std::clamp(rate,8000.,384000.)*.003)));
    }
    void finish(float* l,float* r,int n,unsigned preset,unsigned layout,
                const Values& v,std::uint64_t route)noexcept{
        if(n<=0||!l)return;
        const bool changed=preset!=rendered||layout!=board||model!=v[channel]||cab!=v[cabType]||
                           shift!=v[transpose]||order!=route;
        if(!cold&&changed){
            remaining=length;anchor[0]=last[0];anchor[1]=last[1];
        }
        cold=false;rendered=preset;board=layout;model=v[channel];cab=v[cabType];
        shift=v[transpose];order=route;
        for(int i=0;i<n&&remaining;++i,--remaining){
            const float t=float(length-remaining)/float(length);
            const float weight=t*t*(3-2*t);
            l[i]=anchor[0]+weight*(l[i]-anchor[0]);
            if(r)r[i]=anchor[1]+weight*(r[i]-anchor[1]);
        }
        last[0]=l[n-1];last[1]=r?r[n-1]:last[0];
    }
};
}
