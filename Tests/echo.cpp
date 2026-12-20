#include "../Source/ParallelRig.h"
#include <cassert>
#include <cstdio>


using namespace rift;

struct Probe {
    int rate,block;
    Engine engine;
    Values v=preset(34);
    Probe(int sr,int n):rate(sr),block(n){
        engine.prepare(rate);engine.setModern(true);engine.setHead(int(Head::Razor));
    }
    float play(int ms,bool note=false){
        float peak=0,l[512],r[512];
        for(int pos=0;pos<rate*ms/1000;pos+=block){
            int n=std::min(block,rate*ms/1000-pos);
            for(int i=0;i<n;++i){
                float t=float(pos+i)/rate;
                l[i]=note?.13f*std::sin(2*pi*110*t):0;
            }
            engine.process(l,r,n,v,true);
            for(int i=0;i<n;i++){
                assert(std::isfinite(l[i])&&std::isfinite(r[i]));
                peak=std::max({peak,std::abs(l[i]),std::abs(r[i])});
            }
        }
        return peak;
    }
};

static bool test(int rate,int block){
    Probe hall(rate,block),echo(rate,block),shift(rate,block);
    // The amp is silent by the time the listener opens the reverb.
    assert(hall.play(75,true)>.01f);
    assert(hall.play(125)>.001f);
    hall.v[reverb]=1;
    float oldRoom=hall.play(160);
    // Release a note, bypass the delay before the first repeat, then
    // re-engage it while the input is silent.
    echo.v[delay]=1;
    assert(echo.play(60,true)>.01f);
    echo.play(60);
    echo.v[delay]=0;
    echo.play(150);
    echo.v[delay]=1;
    float oldDelay=echo.play(220);
    // A bypassed Transpose must not hold an old note in its read heads.
    shift.v[transpose]=-2;
    shift.play(80,true);
    shift.engine.setRoute({Route::standard,1<<Route::Shift,true},nullptr,0);
    shift.play(180);
    shift.engine.setRoute({Route::standard,0,true},nullptr,0);
    float oldShift=shift.play(80);
    std::printf("%d Hz / %d  reverb %.8g  delay %.8g  shift %.8g\n",rate,block,oldRoom,oldDelay,oldShift);
    // Keep a positive control for each time effect.
    hall.play(60,true);assert(hall.play(120)>.001f);
    echo.play(60,true);echo.play(250);assert(echo.play(150)>.001f);
    return std::max({oldRoom,oldDelay,oldShift})<.0001f;
}
static float reconnectB(){
    ParallelRig paths;
    Engine a; a.prepare(48000); paths.prepare(48000);
    ParallelState b;
    b.on=true;b.solo=2;b.values=preset(34);b.values[delay]=1;
    auto run=[&](int blocks,bool note){
        assert(paths.configure(b));
        float peak=0,l[128],r[128];
        for(int i=0;i<blocks;i++){
            for(int j=0;j<128;j++)l[j]=note?.08f*std::sin(.025f*(128*i+j)):0.f;
            paths.process(a,l,r,128,preset(34),true,0,2,false,0,true);
            for(int j=0;j<128;j++)peak=std::max({peak,std::abs(l[j]),std::abs(r[j])});
        }
        return peak;
    };
    assert(run(30,true)>.01f);
    b.on=false;run(65,false);
    b.on=true;return run(110,false);
}
int main(){
    bool ok=true;
    for(int rate:{44100,48000,96000})for(int block:{32,127,512})ok=test(rate,block)&&ok;
    const float replay=reconnectB();
    std::printf("Reconnected B peak %.8g\n",replay);
    return ok&&replay<.0001f?0:1;
}
