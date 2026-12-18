#include "lead_control.h"

int main(){
    using namespace lead_test;
    checkControl(tightness);
    for(int sr:{32000,44100,48000,96000,192000}){
        auto level=[&](float amount,float hz){
            return measure(sr,tightness,amount,[hz](float t){return .1f*std::sin(2*pi*hz*t);});
        };
        double low=level(0,82),mid=level(5,82),high=level(10,82);
        double upper=level(10,1600)-level(0,1600);
        std::printf("%d Hz: 82 Hz preamp attenuation at 5 and 10 = %.2f and %.2f dB; 1600 Hz = %.2f dB\n",
                    sr,mid-low,high-low,upper);
        assert(low>mid+1.5 && mid>high+2.5 && std::abs(upper)<.3);
    }
}
