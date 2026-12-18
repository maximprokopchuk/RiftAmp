#include "../Source/DualCab.h"
#include <cassert>
#include <iostream>
using namespace rift::ir;
struct ShortFilter {
    float a=0,b=0,z=0;
    void prepare(const std::vector<float>& x){a=x[0];b=x.size()>1?x[1]:0;z=0;}
    float tick(float x){float y=x*a+z*b;z=x;return y;}
};
int main(){
    DualCab<ShortFilter> pair;
    Kernel a{{1},{},{.5f},{}},b{{.25f},{-.5f},{},{}};
    for(double rate:{32000,44100,48000,88200,96000,192000}){
        for(float mix:{0.f,.25f,.5f,.75f,1.f}){
            pair.prepare(a,b,rate);
            assert(pair.tick(0,1,.5f,mix)==.75f*(1-mix)+.25f*mix);
            assert(pair.tick(1,1,1,mix)==.5f*(1-mix)-.5f*mix);
        }
        pair.prepare(a,b,rate);
        assert(pair.tick(0,1,0,0)==1);
        float previous=1;
        for(int i=0;i<rate/10;i++){
            const float y=pair.tick(0,1,0,1);
            assert(y<=previous&&previous-y<.01f);
            previous=y;
        }
        assert(previous==.25f);
        pair.prepare(a,Kernel{{0,1},{},{},{}},rate);
        assert(pair.tick(0,1,0,0)==1);
        assert(pair.tick(0,0,0,1)>0);
        assert(pair.tick(1,0,0,1)==0);
    }
    std::cout<<"A/B endpoints, linear blend, mono/stereo, mic, smoothing and tails OK\n";
}
