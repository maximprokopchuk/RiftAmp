#pragma once
#include <array>
#include <algorithm>
#include <cstdint>

namespace rift {
// A complete order, three extra bypass switches and the mode switch fit into one
// atomic snapshot. The order remains intact while Simple mode is selected.
struct Route {
    using Order=std::array<int,12>;
    enum Block { Gate,Shift,Octave,Phaser,Fuzz,Drive,Amplifier,Cabinet,Equalizer,Chorus,Delay,Reverb };
    static constexpr Order standard{{0,1,2,3,4,5,6,7,8,9,10,11}};
    static constexpr int optional=(1<<Gate)|(1<<Shift)|(1<<Amplifier);
    Order order=standard;
    int skipped=0;
    bool advanced=false;
    bool valid()const noexcept{
        unsigned bits=0;
        for(int i:order){
            if(i<0||i>=12||(bits&(1u<<i)))return false;
            bits|=1u<<i;
        }
        return !(skipped&~optional);
    }
    void move(int from,int to)noexcept{
        if(from<0||from>=12||to<0||to>=12||from==to)return;
        int id=order[from],step=from<to?1:-1;
        for(int i=from;i!=to;i+=step)order[i]=order[i+step];
        order[to]=id;
    }
    std::uint64_t pack()const noexcept{
        std::uint64_t value=(std::uint64_t(skipped)<<48)|(std::uint64_t(advanced)<<60);
        for(int i=0;i<12;i++)value|=std::uint64_t(order[i])<<(4*i);
        return value;
    }
    static Route unpack(std::uint64_t value)noexcept{
        Route r;
        for(int i=0;i<12;i++)r.order[i]=int(value>>(4*i))&15;
        r.skipped=int(value>>48)&4095;r.advanced=bool((value>>60)&1);
        return (value>>61)==0&&r.valid()?r:Route{};
    }
};
struct ExternalPath {
    bool hasModel=false,hasCab=false;
    virtual float model(float x,int) noexcept=0;
    virtual float cabinetSignal(float x,int channel,float mic,float balance) noexcept=0;
    virtual ~ExternalPath()=default;
};
}
