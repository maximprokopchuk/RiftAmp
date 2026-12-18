#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace rift::ir {
// A mono impulse processes both channels independently. The second impulse pair
// is optional and lets factory slots follow the existing ribbon blend control.
struct Kernel {
    std::vector<float> left,right,ribbonL,ribbonR;
};
template<class Convolver> class DualCab {
    struct Slot {
        Convolver speaker[2],ribbon[2];
        bool hasRibbon=false;
        void init(const Kernel& k){
            speaker[0].prepare(k.left);
            speaker[1].prepare(k.right.empty()?k.left:k.right);
            hasRibbon=!k.ribbonL.empty();
            if(hasRibbon){
                ribbon[0].prepare(k.ribbonL);
                ribbon[1].prepare(k.ribbonR.empty()?k.ribbonL:k.ribbonR);
            }
        }
        float tick(int channel,float sample,float mic) noexcept{
            float y=speaker[channel].tick(sample);
            if(hasRibbon)y+=mic*(ribbon[channel].tick(sample)-y);
            return y;
        }
    };
    Slot slots[2];
    float smoothed[2]={-1,-1},speed=1;
public:
    void prepare(const Kernel& a,const Kernel& b,double rate){
        slots[0].init(a);slots[1].init(b);
        smoothed[0]=smoothed[1]=-1;
        speed=float(1-std::exp(-1./(.005*std::max(rate,8000.))));
    }
    float tick(int channel,float x,float mic,float balance) noexcept{
        const float target=std::isfinite(balance)?std::clamp(balance,0.f,1.f):0.f;
        auto& m=smoothed[channel];
        if(m<0||std::abs(target-m)<1.e-4f)m=target;
        else m+=speed*(target-m);
        // Keep both histories running at the endpoints to preserve IR tails.
        const float a=slots[0].tick(channel,x,mic);
        const float b=slots[1].tick(channel,x,mic);
        return (1.f-m)*a+m*b;
    }
};
}
