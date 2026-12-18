#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace rift {
// A lane uses two bits per sixteenth, from the leftmost pad (low bits) forward.
struct DrumPhrase {
    enum Lane { Kick, Snare, Rack, Floor, Closed, Open, Ride, Bell, Crash, China, Click, lanes };
    enum Tool { Variation, Breakdown, DoubleKick, Fill, Copy, Clear };
    std::array<std::uint64_t,lanes> rows{};
    unsigned muted=0;
    bool operator==(const DrumPhrase& b)const{return rows==b.rows && muted==b.muted;}
    bool operator!=(const DrumPhrase& b)const{return !(*this==b);}
    int get(int lane,int step)const noexcept{
        return unsigned(lane)<lanes && unsigned(step)<32 ? int((rows[lane]>>(step*2))&3) : 0;
    }
    void set(int lane,int step,int strength)noexcept{
        if(unsigned(lane)>=lanes || unsigned(step)>=32)return;
        auto& row=rows[lane];
        const int shift=step*2;
        row=(row&~(std::uint64_t(3)<<shift))|(std::uint64_t(std::clamp(strength,0,3))<<shift);
        // Keep mutually exclusive articulations on the same instrument playable.
        if(strength>0 && lane>=Closed && lane<=Bell)set(lane^1,step,0);
    }
    bool valid()const noexcept{
        if(muted >= (1u<<lanes))return false;
        for(int i=0;i<32;++i)if((get(Open,i)&&get(Closed,i))||(get(Bell,i)&&get(Ride,i)))return false;
        return true;
    }
    // A variation only changes bar two. Fills replace the final two beats.
    void apply(Tool tool,int variation=0){
        const int which=std::clamp(variation,0,2);
        if(tool==Clear){*this={};return;}
        if(tool==Copy){
            for(auto& row:rows)row=(row&0xffffffffull)|(row<<32);
            return;
        }
        auto sequence=[&](int lane,std::uint32_t bits,int first=0){
            for(int i=first;i<32;++i)set(lane,i,(bits&(1u<<(31-i)))?(i%4?2:3):0);
        };
        if(tool==DoubleKick){
            constexpr std::uint32_t kicks[]={0xffffffffu,0xeeeeeeeeu,0xff88ffffu};
            sequence(Kick,kicks[which]);
            muted&=~(1u<<Kick);return;
        }
        if(tool==Breakdown){
            *this={};
            constexpr std::uint32_t kicks[]={0xc0808898u,0x9060c219u,0xe1018e08u};
            sequence(Kick,kicks[which]);
            sequence(Snare,which==2?0x00800008:0x00800080);
            sequence(China,which==1?0x80808880:0x08888888);
            set(China,0,0);set(Crash,0,3);set(Floor,31,2);
            return;
        }
        const int from=tool==Variation?16:24;
        for(int j=0;j<lanes;++j)for(int i=from;i<32;++i)set(j,i,0);
        if(tool==Variation){
            constexpr std::uint32_t kicks[]={0xa4b6u,0xe492u,0xc3b9u};
            sequence(Kick,kicks[which],16);
            sequence(Snare,which==1?0x0080u:0x0808u,16);
            sequence(which==0?Ride:which==1?China:Open,0x2aaau,16);
            if(!which)set(Bell,28,3);
            set(Crash,16,3);set(Snare,27,1);
        }else{
            // Snare roll, descending tom run, alternating feet and hands.
            constexpr int hands[][8]={{Snare,Snare,Snare,Snare,Snare,Snare,Rack,Floor},
                {Snare,Snare,Rack,Rack,Rack,Floor,Floor,Floor},
                {Snare,Rack,-1,-1,Rack,Floor,-1,-1}};
            for(int i=0;i<8;i++){
                const int lane=hands[which][i];
                set(lane<0?Kick:lane,i+24,i==0||i==4||i==7?3:(i==1&&!which?1:2));
            }
            if(which!=2){set(Kick,24,3);set(Kick,28,2);}
            set(China,24,3);
        }
    }
};

struct DrumMix {
    enum Index { Kick, Snare, Toms, Metal, Punch, Room, Human, size };
    std::array<int,size> value{{100,100,100,100,0,0,0}};
    static int limit(int i){return i<Punch?150:100;}
    static DrumMix live(){return {{110,106,108,115,42,30,48}};}
    std::uint64_t pack()const noexcept{
        std::uint64_t result=0;
        for(int i=0;i<size;++i)result|=std::uint64_t(std::clamp(value[i],0,limit(i)))<<(8*i);
        return result;
    }
    static DrumMix unpack(std::uint64_t bits)noexcept{
        DrumMix out;
        for(auto& n:out.value){n=int(bits&255);bits>>=8;}
        return out;
    }
};
}
