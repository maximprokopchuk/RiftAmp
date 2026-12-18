#include "../Source/Engine.h"
#include <cassert>
#include <random>
#include <cstdio>
using namespace rift;
struct TestInsert final:ExternalPath{
    int calls[2]{};
    TestInsert(){hasCab=hasModel=true;}
    float model(float x,int c) noexcept override{calls[c]++;return x*x;}
    float cabinetSignal(float x,int,float,float) noexcept override{return x*.5f;}
};
int main(){
    std::mt19937 rnd(512);
    for(int rate:{44100,48000,96000}){
        Engine engine;engine.prepare(rate);
        Route custom;
        auto input=preset(2);input[fuzz]=1;input[phaser]=1;input[oct]=1;input[transpose]=-2;
        for(int iter=0;iter<200;iter++){
            custom.advanced=true;
            std::shuffle(custom.order.begin(),custom.order.end(),rnd);
            custom.skipped=int(rnd())&Route::optional;
            auto r=Route::unpack(custom.pack());
            assert(r.order==custom.order&&r.skipped==custom.skipped&&r.advanced);
            engine.setRoute(r,nullptr,.35f);
            float l[257]{},right[257]{};
            for(auto& x:l)x=(int(rnd()%2001)-1000)*.0001f;
            engine.process(l,right,257,input,true);
            for(auto x:l)assert(std::isfinite(x)&&std::abs(x)<.98f);
            for(auto x:right)assert(std::isfinite(x)&&std::abs(x)<.98f);
        }
    }
    Route broken;broken.advanced=true;broken.order[4]=broken.order[1];
    assert(!broken.valid()&&Route::unpack(broken.pack()).order==Route::standard);
    Route test;test.advanced=true;test.skipped=(1<<Route::Gate);
    auto render=[&](Route route,TestInsert& ext){
        Engine e;e.prepare(48000);
        e.setRoute(route,&ext,.35f);
        auto p=preset(0);p[space]=p[eq]=p[boost]=p[output]=0;
        std::array<float,512> y{};y[0]=.6f;
        e.process(y.data(),nullptr,512,p);
        return y;
    };
    TestInsert ext;
    auto first=render(test,ext);
    assert(ext.calls[0]==512&&ext.calls[1]==512);
    test.move(7,6);
    auto second=render(test,ext);
    assert(std::abs(first[0]-second[0])>.01f);
    test.skipped|=1<<Route::Amplifier;
    auto third=render(test,ext);
    assert(ext.calls[0]==1024&&ext.calls[1]==1024&&second!=third);
    test.advanced=false;
    assert(render(test,ext)==render(Route{},ext));
    std::puts("600 permutations, bypass, restore, stereo and non-commuting blocks OK");
}
