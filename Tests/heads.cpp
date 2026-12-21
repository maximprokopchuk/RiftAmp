#include "../Source/Engine.h"
#include "../Source/Factory.h"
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

// Attack followed by a low, damped string, then a soft fretted note.
// Probe the factory signal path with an original synthetic DI at two block sizes.
void articulation(int rate,int block){
    for(int id:catalogue){
        Engine engine;engine.prepare(rate);engine.setHead(id);engine.setFocused(true);
        const auto v=factory::tone(0);
        std::array<float,256> data{};
        double energy[4]={};int samples[4]={};
        for(int start=0;start<rate;start+=block){
            for(int i=0;i<block;i++){
                const float t=float(start+i)/rate;
                data[i]=t<.22f ? .043f*std::exp(-t/.043f)*(std::sin(2*pi*73*t)
                    +.45f*std::sin(2*pi*219*t)+.21f*std::sin(2*pi*1533*t))
                    : t>=.3f && t<.5f ? .0015f*std::sin(2*pi*659*t) : 0;
            }
            engine.process(data.data(),nullptr,block,v);
            for(int i=0;i<block;i++){
                const float t=float(start+i)/rate;
                assert(std::isfinite(data[i]));
                const int w=t<.035f?0:t>=.070f&&t<.155f?1:t>=.35f&&t<.47f?2:t>=.90f?3:-1;
                if(w>=0){energy[w]+=data[i]*data[i];samples[w]++;}
            }
        }
        for(int i=0;i<4;i++)energy[i]=std::sqrt(energy[i]/samples[i]);
        std::printf("%d %d %d: body %.1f dB soft %.1f dB tail %.6f\n",rate,block,id,
                    20*std::log10(energy[1]/energy[0]),20*std::log10(energy[2]/energy[0]),energy[3]);
        assert(energy[0]>.001 && energy[1]>.40*energy[0] && energy[1]<2.5*energy[0]);
        assert(energy[2]>.10*energy[0] && energy[3]<.0001);
    }
}

void strikeControls(int rate){
    using Clip=std::vector<float>;
    auto render=[&](int size,bool change){
        Engine engine;engine.prepare(rate);engine.setHead(int(Head::Strike));
        auto v=factory::tone(0);
        v[presence]=0;v[treble]=2;
        Clip silence(256);
        engine.process(silence.data(),nullptr,int(silence.size()),v);
        for(float x:silence)assert(x==0);
        // Same MIDI/automation events at non-aligned sample offsets.
        Clip audio(13003);
        for(int i=0;i<int(audio.size());i++)audio[i]=.06f*std::sin(2*pi*997*i/rate);
        int start=0;
        for(int end:{4001,7813,13003}){
            if(change&&start==4001)v[presence]=10;
            if(change&&start==7813)v[treble]=10;
            for(int i=start;i<end;i+=size)
                engine.process(audio.data()+i,nullptr,std::min(size,end-i),v);
            start=end;
        }
        for(float x:audio)assert(std::isfinite(x)&&std::abs(x)<.98f);
        return audio;
    };
    const auto fixed=render(128,false),sweep=render(128,true);
    assert(sweep==render(23,true));
    assert(std::equal(sweep.begin(),sweep.begin()+4001,fixed.begin()));
    double diff=0,base=0;
    for(int i=4001;i<4017;i++)assert(std::abs(sweep[i]-fixed[i])<.003f);
    for(int i=7000;i<7800;i++){diff+=std::abs(sweep[i]-fixed[i]);base+=std::abs(fixed[i]);}
    assert(base>.001 && diff>.08*base);

    // Repeated low-string attacks get extra definition. A sustained note
    // with the same input level returns to the static contour.
    StrikeTiming k;k.prepare(rate);
    auto level=[&](float low,bool attack){
        StrikeContour c;c.prepare(rate);c.set(factory::tone(0));
        double energy=0;
        for(int i=0;i<rate/16;i++){
            const float out=c.tick(std::sin(2*pi*1860*i/rate),k,low,.04f-low,attack?1.f:0.f);
            if(i>rate/32)energy+=out*out;
        }
        return energy;
    };
    assert(level(.018f,true)>2*level(.018f,false));
    assert(level(.006f,true)==level(.006f,false));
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
        switches(sr);strikeControls(sr);
        for(int block:{64,251})articulation(sr,block);
        for(int q:{1,2,4})for(int ch=0;ch<3;ch++){
            std::array<Block,headCount> result;
            for(int i=0;i<headCount;++i){
                result[i]=render(i,sr,q,ch);
                for(int j=0;j<i;++j)assert(result[j]!=result[i]);
            }
        }
        std::printf("%d Hz, 5 current + 2 stored heads x 3 channel settings x 3 quality modes and simultaneous changes OK\n",sr);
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
