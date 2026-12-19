#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace rift;
using Block=std::array<float,2048>;
struct Capture final:ExternalPath {
    Capture(){hasModel=true;}
    float model(float x,int)noexcept override{return .4f*x;}
    float cabinetSignal(float x,int,float,float)noexcept override{return x;}
};

Block guitar(float sr,float volume=.04f){
    Block b{};
    for(int i=0;i<int(b.size());++i){
        float t=2*pi*i/sr;
        b[i]=volume*(std::sin(73*t)+.43f*std::sin(231*t)+.28f*std::sin(1531*t));
    }
    return b;
}

Block render(int head,int rate,int quality,int ch,float drive=.04f,bool nam=false){
    Engine engine;
    Capture capture;
    engine.prepare(rate);engine.setHead(head);engine.setQuality(quality);
    auto v=preset(8);
    v[channel]=float(ch);v[gate]=-90;v[boost]=0;v[cabinet]=0;v[output]=-15;
    if(nam)engine.setRoute({},&capture,.5f);
    auto block=guitar(float(rate),drive);
    engine.process(block.data(),nullptr,int(block.size()),v);
    double energy=0;
    for(float x:block){assert(std::isfinite(x)&&std::abs(x)<.98f);energy+=x*x;}
    assert(energy>1.e-6);
    return block;
}

void switches(int rate){
    Engine e;e.prepare(rate);
    auto v=preset(8);
    v[gate]=-90;v[cabinet]=0;
    auto b=guitar(float(rate));
    e.process(b.data(),nullptr,int(b.size()),v);
    int index=0;
    for(int wanted:{2,4,1,3,0}){
        auto old=e;
        auto left=guitar(float(rate)),ref=left,right=left;
        old.process(ref.data(),nullptr,1,v);
        e.setHead(wanted);e.setQuality(1<<(index++%3));
        e.process(left.data(),right.data(),int(left.size()),v);
        assert(left[0]==ref[0]&&left==right);
        for(float x:left)assert(std::isfinite(x)&&std::abs(x)<.98f);
    }
    // Requests faster than the transition are coalesced. The last one wins.
    for(int i=0;i<50;++i){
        e.setHead((i+2)%headCount);e.setQuality(1<<(i%3));
        e.process(b.data(),nullptr,11,v);
    }
    auto alternate=e;
    e.setHead(3);alternate.setHead(4);
    for(int i=0;i<4;i++){
        auto x=guitar(float(rate)),y=x;
        e.process(x.data(),nullptr,int(x.size()),v);
        alternate.process(y.data(),nullptr,int(y.size()),v);
        if(i==3)assert(x!=y);
    }
}
}
int main(){
    for(int sr:{32000,44100,48000,96000,192000}){
        switches(sr);
        for(int q:{1,2,4})for(int ch=0;ch<3;ch++){
            std::array<Block,headCount> result;
            for(int i=0;i<headCount;++i){
                result[i]=render(i,sr,q,ch);
                for(int j=0;j<i;++j)assert(result[j]!=result[i]);
            }
        }
        std::printf("%d Hz, 6 heads x 3 channels x 3 quality modes and simultaneous changes OK\n",sr);
    }
    const auto reference=render(0,48000,2,2);
    assert(reference==render(-1,48000,2,2)&&reference==render(headCount,48000,2,2));
    const auto external=render(0,48000,2,2,.07f,true);
    for(int i=0;i<headCount;++i){
        assert(render(i,48000,2,2,.07f,true)==external);
        // Reject gain-only variations. Measure the nonlinearity of each head
        // by scaling a quiet take, with the shared Lead detector disabled.
        auto soft=render(i,48000,2,1,.005f),loud=render(i,48000,2,1,.08f);
        double error=0;
        for(size_t j=0;j<soft.size();++j)error+=std::abs(16*soft[j]-loud[j]);
        assert(error>.1);
    }
    std::puts("Fallback, nonlinear drive response and external NAM priority OK");
}
