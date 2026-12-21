#include "../Source/Engine.h"
#include "../Source/Factory.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#if defined(__SSE2__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace {
using namespace rift;
constexpr double tau=6.283185307179586;
constexpr int rate=48000;

void resamplerDelay(int quality,double expected){
    // DC group delay of the resampling filters alone, in host samples.
    HalfbandPair outer,inner;
    auto identity=[](float x){return x;};
    double sum=0,moment=0;
    for(int i=0;i<512;i++){
        const float x=i?0.f:1.f;
        const float y=quality==1?x:quality==2?outer.tick(x,identity):
            outer.tick(x,[&](float u){return inner.tick(u,identity);});
        sum+=y;moment+=i*double(y);
    }
    std::printf("%dx resampler DC delay %.6f samples\n",quality,moment/sum);
    assert(std::abs(sum-1)<1e-5 && std::abs(moment/sum-expected)<1e-4);
}

double residual(int quality,int bin,bool strike=false){
    // Periodic input, integer bin. Subtract DC and each in-band harmonic
    // using orthogonal projections. No FFT window or swept-sine leakage.
    constexpr int n=4096;
    Engine engine;engine.prepare(rate);engine.setQuality(quality);
    auto v=preset(0);
    if(strike){
        engine.setHead(int(Head::Strike));
        v=factory::tone(0);v[presence]=10;
    }else{
        v[gain]=8;v[gate]=-90;v[cabinet]=0;v[output]=-20;
    }
    float samples[n];
    for(int repeat=0;repeat<7;repeat++){
        for(int i=0;i<n;++i)samples[i]=.15f*std::sin(tau*((i*bin)%n)/n);
        engine.process(samples,nullptr,n,v);
    }
    double energy=0,dc=0;
    for(float sample:samples){dc+=sample;energy+=double(sample)*sample;}
    assert(energy>1e-6);
    double remainder=energy-dc*dc/n;
    for(int k=bin;k<n/2;k+=bin){
        double re=0,im=0;
        for(int i=0;i<n;++i){
            const double p=tau*((i*k)%n)/n;
            re+=samples[i]*std::cos(p);im+=samples[i]*std::sin(p);
        }
        remainder-=2*(re*re+im*im)/n;
    }
    return 10*std::log10(std::max(remainder/energy,1e-14));
}

void selections(int sr){
    auto render=[&](int factor,bool repeated){
        Engine engine;engine.prepare(sr);
        if(factor)engine.setQuality(factor);
        auto v=preset(0);
        std::array<float,4096> x{};
        for(int i=0;i<int(x.size());++i)x[i]=.09f*std::sin(.1f*i)+.052f*std::sin(.52f*i);
        const int block=repeated?137:int(x.size());
        for(int i=0;i<int(x.size());i+=block){
            if(repeated)engine.setQuality(factor);
            engine.process(x.data()+i,nullptr,std::min(block,int(x.size())-i),v);
        }
        return x;
    };
    const auto original=render(0,false);
    assert(original==render(2,true) && original==render(-1,false));
    for(int q:{1,4}){
        const auto once=render(q,false);
        assert(once!=original && once==render(q,true));
    }
}

void transitions(){
    Engine engine;engine.prepare(rate);
    auto v=preset(0);v[gate]=-90;v[cabinet]=0;
    std::array<float,73> x{},right{};
    int pos=0;
    auto run=[&](bool bypass){
        for(float& sample:x){sample=.075f*std::sin(tau*113*pos/rate);++pos;}
        auto dry=x;
        engine.process(x.data(),right.data(),int(x.size()),v,true);
        for(size_t i=0;i<x.size();i++){
            assert(std::isfinite(x[i]) && std::abs(x[i])<.98f && x[i]==right[i]);
            if(bypass)assert(x[i]==dry[i]);
        }
    };
    for(int i=0;i<24;i++)run(false);
    for(int q:{4,1,2,1,4,2}){
        Engine before=engine;
        std::array<float,13*73> held{};
        for(int i=0;i<int(held.size());i++)held[i]=.075f*std::sin(tau*113*(pos+i)/rate);
        before.process(held.data(),nullptr,int(held.size()),v);
        engine.setQuality(q);
        run(false);
        assert(x[0]==held[0]); // First sample still comes entirely from the old path.
        for(int i=0;i<12;i++)run(false);
        double change=0;
        for(size_t i=0;i<x.size();i++)change+=std::abs(x[i]-held[held.size()-x.size()+i]);
        assert(change>.001);
    }
    engine.prepare(rate);v[power]=0;
    for(int bypass=1;bypass>=0;--bypass){
        if(!bypass){engine.prepare(rate);v[power]=1;}
        for(int i=0;i<180;i++){
            engine.setQuality(1<<(i%3));
            run(bypass!=0);
        }
    }
}

void benchmark(){
    using Buffer=std::array<float,rate>;
    Buffer input{},left{},right{};
    for(int i=0;i<rate;i++)input[i]=.085f*std::sin(tau*110*i/rate)+.027f*std::sin(tau*167*i/rate);
    auto v=preset(0);
    constexpr int trials=7;
    Engine engines[3];
    for(auto& engine:engines)engine.prepare(rate);
    double times[3][trials]{};
    float result[3]{};
#if defined(__SSE2__) || defined(_M_X64)
    // Match the audio callback's denormal handling on x86.
    const auto flags=_mm_getcsr();
    _mm_setcsr(flags|0x8040);
#endif
    for(int trial=-1;trial<trials;trial++){
        for(int i=0;i<3;i++){
            const int index=(trial+1+i)%3;
            auto& engine=engines[index];
            left=right=input;
            const auto begin=std::clock();
            for(int j=0;j<rate;j+=128){
                engine.setQuality(1<<index);
                engine.process(left.data()+j,right.data()+j,128,v);
            }
            if(trial>=0)times[index][trial]=1000.*(std::clock()-begin)/CLOCKS_PER_SEC;
            result[index]=left.back();
        }
    }
#if defined(__SSE2__) || defined(_M_X64)
    _mm_setcsr(flags);
#endif
    for(int i=0;i<3;i++){
        std::sort(times[i],times[i]+trials);
        std::printf("%dx median %.2f ms per stereo second, final sample %.6f\n",1<<i,times[i][trials/2],result[i]);
    }
}
}

int main(int argc,char** argv){
    resamplerDelay(1,0);resamplerDelay(2,2.861256);resamplerDelay(4,4.291884);
    for(int sr:{32000,44100,48000,96000,192000})selections(sr);
    transitions();
    for(int bin:{155,331,557,787}){
        const double a=residual(1,bin),b=residual(2,bin),c=residual(4,bin);
        std::printf("%7.1f Hz residual 1x/2x/4x  %.2f / %.2f / %.2f dB\n",bin*rate/4096.,a,b,c);
        assert(b<a-7 && c<b-7);
    }
    // High fretted notes at full Presence. Check the inharmonic energy
    // relative to the output, so a simple volume cut cannot pass.
    for(int bin:{75,85,111}){
        const double a=residual(2,bin,true),b=residual(4,bin,true);
        std::printf("Strike %.1f Hz residual 2x/4x %.2f / %.2f dB\n",bin*rate/4096.,a,b);
        assert(a<-34 && b<-46);
    }
    if(argc>1 && std::strcmp(argv[1],"--bench")==0)benchmark();
}
