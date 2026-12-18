#include "lead_control.h"
#include <random>

int main(){
    using namespace lead_test;
    checkControl(stringNoise);
    auto friction=[&](float amount){
        Engine engine;engine.prepare(48000);
        auto v=preset(0);v[stringNoise]=amount;
        std::mt19937 rng(31);
        std::array<float,12000> x{};
        float previous=0;
        for(auto& sample:x){
            const float raw=(int(rng()%65536)-32768)/32768.f;
            sample=.007f*(raw-previous);
            previous=raw;
        }
        engine.process(x.data(),nullptr,int(x.size()),v);
        double energy=0;
        for(int i=6000;i<12000;++i)energy+=x[i]*x[i];
        return 10*std::log10(energy/6000);
    };
    double off=friction(0),defaultLevel=friction(5),high=friction(10);
    std::printf("Lead output on high-band noise %.2f / %.2f / %.2f dBFS\n",off,defaultLevel,high);
    assert(defaultLevel<off-12 && high<defaultLevel-7);
    for(int sr:{32000,44100,48000,96000,192000}){
        auto level=[&](float amount,float hz){
            return measure(sr,stringNoise,amount,[hz](float t){return .01f*std::sin(2*pi*hz*t);},true);
        };
        // Isolate both detectors. Include the post-clipping level recovery
        // filter, omitting clipping itself to quantify suppression directly.
        for(float hz: {80.f,5600.f}){
            double low=level(0,hz),mid=level(5,hz),max=level(10,hz);
            std::printf("%d Hz: %.0f Hz attenuation at 5 and 10 = %.2f and %.2f dB\n",sr,hz,mid-low,max-low);
            assert(mid<low-10 && max<mid-3 && max>low-56);
        }
        // A voiced mid-band note survives even with full suppression.
        assert(std::abs(level(10,494)-level(0,494))<.2);
    }
}
