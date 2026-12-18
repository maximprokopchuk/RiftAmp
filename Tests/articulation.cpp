#include "../Source/Engine.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

// A reproducible level test, independent of anyone's recorded DI.
int main(){
    using namespace rift;
    std::mt19937 random(17);
    for(int rate: {44100,48000,96000}){
        auto rms=[&](int source){
            Engine engine;engine.prepare(rate);
            auto settings=preset(0);
            float samples[128]{};double energy=0;int countOut=0;
            float last=0;
            for(int k=0;k<rate/3;k+=128){
                for(int i=0;i<128;i++){
                    float a=2*pi*494.f*(k+i)/rate;
                    float noise=float(int(random()%65536)-32768)/32768;
                    samples[i]=source==2?.007f*(noise-last):
                        (source==0?.08f:.004f)*(std::sin(a)+.46f*std::sin(2*a)+.24f*std::sin(3*a));
                    last=noise;
                }
                engine.process(samples,nullptr,128,settings);
                if(k>rate/10)for(float s:samples){energy+=s*s;countOut++;}
            }
            return 10*std::log10(energy/countOut);
        };
        auto hard=rms(0),soft=rms(1),noise=rms(2);
        std::printf("%d Hz: pick %.1f, quiet note %.1f, high-band noise %.1f dBFS\n",rate,hard,soft,noise);
        assert(soft>hard-5 && soft< hard+5 && noise<soft-9);
    }
}
