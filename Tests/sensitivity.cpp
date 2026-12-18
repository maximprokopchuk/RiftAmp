#include "lead_control.h"

int main(){
    using namespace lead_test;
    checkControl(sensitivity);
    auto tapped=[&](float amount){
        Engine engine;engine.prepare(48000);
        auto v=preset(0);v[sensitivity]=amount;
        std::array<float,12000> x{};
        for(int i=0;i<int(x.size());++i){
            const float p=2*pi*494.f*i/48000;
            x[i]=.004f*(std::sin(p)+.42f*std::sin(2*p)+.18f*std::sin(3*p));
        }
        engine.process(x.data(),nullptr,int(x.size()),v);
        double energy=0;
        for(int i=6000;i<12000;++i)energy+=x[i]*x[i];
        return 10*std::log10(energy/6000);
    };
    double low=tapped(0),defaultLevel=tapped(5),high=tapped(10);
    std::printf("Lead output on a quiet note %.2f / %.2f / %.2f dBFS\n",low,defaultLevel,high);
    assert(defaultLevel>low+2 && high>defaultLevel+1.5);
    for(int sr:{32000,44100,48000,96000,192000}){
        auto level=[&](float amount,float amp,float hz){
            return measure(sr,sensitivity,amount,[=](float t){return amp*std::sin(2*pi*hz*t);});
        };
        double quiet0=level(0,.004f,494),quiet5=level(5,.004f,494),quiet10=level(10,.004f,494);
        double pick=level(10,.08f,494)-level(0,.08f,494);
        double scrape=level(10,.004f,5600)-level(0,.004f,5600);
        std::printf("%d Hz: quiet 494 Hz preamp %.2f / %.2f / %.2f dBFS, pick range %.2f dB, rub range %.2f dB\n",
                    sr,quiet0,quiet5,quiet10,pick,scrape);
        assert(quiet5>quiet0+3 && quiet10>quiet5+2 && std::abs(pick)<1.5 && std::abs(scrape)<.1);
    }
}
