#include "../Source/Drums.h"
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace rift;
#define CHECK(v) do{if(!(v))throw std::runtime_error(std::string("Drum test at ")+std::to_string(__LINE__));}while(false)
struct Stream {
    std::vector<int> data;
    size_t pos=0;
    void writeInt(int n){data.push_back(n);}
    int readInt(){return data.at(pos++);}
    int getNumBytesRemaining()const{return int(data.size()-pos)*4;}
};
static std::vector<float> render(Drums& kit,int sr,int block,int pattern){
    kit.prepare(sr);
    std::vector<float> result(sr*4);
    for(int i=0;i<sr*2;i+=block){
        int count=std::min(block,sr*2-i);
        kit.mixInto(result.data()+i,result.data()+sr*2+i,count,true,pattern,245,65);
    }
    for(float sample:result)CHECK(std::isfinite(sample)&&std::abs(sample)<=.99f);
    return result;
}
int main(){
    using P=DrumPhrase;
    Drums kit,other;
    for(int p=0;p<numGrooves;++p){
        auto base=Drums::factory(p);
        CHECK(base.valid()&&!kit.edited(p)&&kit.phrase(p)==base);
        for(auto tool:{P::Variation,P::Breakdown,P::DoubleKick,P::Fill,P::Copy,P::Clear}){
            for(int i=0;i<3;++i){
                auto edited=base;edited.apply(tool,i);
                CHECK(edited.valid());
                for(int lane=0;lane<P::lanes;++lane){
                    for(int step=0;step<32;++step){
                        if((tool==P::Variation&&step<16)||(tool==P::Fill&&step<24))
                            CHECK(edited.get(lane,step)==base.get(lane,step));
                        if(tool==P::Copy)CHECK(edited.get(lane,step)==base.get(lane,step%16));
                        if(tool==P::DoubleKick&&lane==0&&i==0)CHECK(edited.get(lane,step)>0);
                        if(tool==P::Clear)CHECK(edited.get(lane,step)==0);
                    }
                }
            }
        }
        base.apply(P::Breakdown,p%3);base.apply(P::Fill,p%3);base.muted=1u<<(p%P::lanes);
        base.set(P::Open,p,1);base.set(P::Closed,p,3);CHECK(!base.get(P::Open,p));
        kit.change(p,base);CHECK(kit.edited(p));
    }
    kit.setMixer(DrumMix::live());
    Stream state;kit.write(state);
    CHECK(state.data.size()*4==1264);
    other.restore(&state);
    CHECK(state.getNumBytesRemaining()==0&&other.mixer().pack()==kit.mixer().pack());
    for(int p=0;p<numGrooves;++p)CHECK(other.phrase(p)==kit.phrase(p));
    state.pos=0;
    for(int rate:{44100,48000,96000}){
        auto ref=render(kit,rate,127,4);
        CHECK(render(other,rate,511,4)==ref);
        other.setMixer({});
        auto dry=render(other,rate,127,4);
        CHECK(dry!=ref);
        for(int i=0;i<DrumMix::size;++i){
            auto next=DrumMix{};next.value[i]=i<DrumMix::Punch?0:100;
            other.setMixer(next);
            CHECK(render(other,rate,321,4)!=dry);
        }
        other.setMixer(DrumMix::live());
        std::cout<<rate<<" Hz, all 7 controls and identical recall across block sizes OK\n";
    }
    for(auto count:{0,1,7,315,316}){
        auto bad=state;bad.data.resize(count);
        if(count==316)bad.data[60]^=1;
        other.restore(&bad);
        CHECK(!other.edited(4)&&other.mixer().pack()==DrumMix{}.pack());
        state.pos=0;other.restore(&state);
    }
    auto mute=kit.phrase(0);mute.muted=(1u<<P::lanes)-1;kit.change(0,mute);
    for(float y:render(kit,48000,32,0))CHECK(y==0);
    std::thread writer([&]{
        for(int i=0;i<8000;++i){
            auto current=kit.phrase(0);current.apply(P::Breakdown,i%3);
            kit.change(0,current);kit.setMixer(i%2?DrumMix::live():DrumMix{});
        }
    });
    render(kit,48000,64,0);writer.join();
    std::cout<<"Editing, mutes, checksum, truncated records and concurrent updates OK\n";
}
