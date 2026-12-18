#include "../Source/Phase.h"
#include "../Source/CabinetData.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <random>

namespace {
using Samples=std::vector<float>;
using rift::ir::align;
void reject(const Samples& a,const Samples& b,double rate=48000){
    const auto result=align(a,b,rate);
    assert(result.shiftB==0 && !result.invertB && result.confidence==0);
}
void expect(const Samples& a,const Samples& b,double rate,int shift,bool inverted,float minScore=.99999f){
    const auto result=align(a,b,rate);
    assert(result.shiftB==shift && result.invertB==inverted);
    assert(result.confidence>=minScore && result.confidence<=1);
}
Samples factory(int id){
    return Samples(rift::impulses[id],rift::impulses[id]+384);
}
Samples offset(const Samples& source,int length,float gain){
    Samples v(length,0.f);
    for(float sample:source)v.push_back(gain*sample);
    return v;
}

// Slow independent check on the shipping impulse responses.
void factoryPairs(){
    for(int i=0;i<6;++i)for(int j=0;j<6;++j){
        auto a=factory(i),b=factory(j);
        double a2=0,b2=0;
        for(double sample:a)a2+=sample*sample;
        for(double sample:b)b2+=sample*sample;
        int shift=0;
        double best=0;
        for(int lag=-383;lag<=383;++lag){
            double prod=0;
            for(int t=0;t<384;++t)if(t>=lag&&t-lag<384)
                prod+=double(a[t])*b[t-lag];
            if(std::abs(prod)>std::abs(best)){best=prod;shift=lag;}
        }
        auto result=align(a,b,48000);
        const double score=std::abs(best)/std::sqrt(a2*b2);
        assert(score>.8 && std::abs(result.confidence-score)<1e-6);
        assert(result.shiftB==shift && result.invertB==(best<0));
        expect(a,offset(b,73,-.35f),48000,shift-73,best>=0,.8f);
    }
}

void delays(){
    const auto a=factory(0);
    for(int rate:{8000,32000,44100,48000,88200,96000,192000,384000}){
        const int boundary=rate/50;
        for(int samples:{0,1,16,boundary-1,boundary}){
            expect(a,offset(a,samples,.005f),rate,-samples,false);
            expect(offset(a,samples,8),a,rate,samples,false);
            expect(a,offset(a,samples,-2),rate,-samples,true);
            expect(offset(a,samples,-.25f),a,rate,samples,true);
        }
        reject(a,offset(a,boundary+1,-1),rate);
        reject(offset(a,boundary+1,1),a,rate);
    }
    expect({.5f},{-1.f},48000,0,true);
    expect({1.f,0.f,0.f},{0.f,-1.f},48000,-1,true);
    expect({1e-8f,0.f},{0.f,0.f,1e15f},48000,-2,false);
}

void unreliable(){
    const auto a=factory(1);
    reject({},a);
    reject(a,{});
    reject(a,Samples(384));
    reject(Samples(384,.1f),a);
    reject(a,Samples(384,1.e-16f));
    reject(a,a,0);
    reject(a,a,std::numeric_limits<double>::quiet_NaN());
    reject(a,a,std::numeric_limits<double>::infinity());
    reject(a,Samples(76801,.1f),384000);
    reject({0,1,std::numeric_limits<float>::quiet_NaN()},a);
    reject({1},{1,0,0,0,0,-1}); // ambiguous peaks of opposite polarity
    reject({1},{1,0,0,0,0,1});  // two equally strong arrivals
    std::mt19937 rng(1729);
    std::uniform_real_distribution<float> noise(-.1f,.1f);
    for(int i=0;i<24;i++){
        Samples x(500+i),y(882-i);
        for(auto& v:x)v=noise(rng);
        for(auto& v:y)v=noise(rng);
        // A per-overlap normalization would report an exact match at the edge.
        x.front()=y.back()=.5f;
        reject(x,y);
    }
}

void corrections(){
    Samples l={1,.5f,-.5f},r={0,-1,.3f};
    rift::ir::apply(l,r,2,true);
    assert(l==Samples({0,0,-1,-.5f,.5f}));
    assert(r==Samples({0,0,0,1,-.3f}));
    rift::ir::apply(l,r,-2,true);
    assert(l==Samples({1,.5f,-.5f}) && r==Samples({0,-1,.3f}));
    rift::ir::apply(l,r,-5,false);
    assert(l.empty() && r.empty());
    const Samples original=factory(4);
    l=original;
    rift::ir::apply(l,r,17,false);
    assert(r.empty() && l==offset(original,17,1));
    rift::ir::apply(l,l,-17,true);
    assert(l==offset(original,0,-1));
    auto a=original,b=offset(a,112,-1);
    auto result=align(a,b,48000);
    rift::ir::apply(a,r,-result.shiftB,false);
    rift::ir::apply(b,r,0,result.invertB);
    assert(a==b);
}

void largest(){
    Samples a=factory(2);
    auto b=offset(a,7680,-.8f);
    a.resize(76800);
    b.resize(76800);
    const auto start=std::chrono::steady_clock::now();
    expect(a,b,384000,-7680,true);
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::printf("200 ms @ 384 kHz, -7680 samples and inverted, %.2f ms offline\n",ms);
}
}
int main(){
    factoryPairs();
    delays();
    unreliable();
    corrections();
    largest();
    std::puts("Cabinet correlation, polarity, timing and rejection OK");
}
