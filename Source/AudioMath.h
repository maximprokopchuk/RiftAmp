#pragma once
#include "Parameters.h"
namespace rift {
inline constexpr float pi=3.14159265358979f;
inline float lin(float dB){return std::exp2(dB/6.0206f);}
inline float mix(float a,float b,float t){return a+t*(b-a);}
inline float sat(float x){
    x=std::clamp(x,-3.f,3.f);
    return x*(27+x*x)/(27+9*x*x);
}
struct One {
    float z=0;
    float lp(float x,float k){return z+=k*(x-z);}
    float hp(float x,float k){return x-lp(x,k);}
};
struct Filter {
    float b0=1,b1=0,b2=0,a1=0,a2=0;
    double z1=0,z2=0;
    float tick(float x){
        const double y=b0*x+z1;
        z1=b1*x-a1*y+z2;z2=b2*x-a2*y;
        return float(y);
    }
    void design(float sr,float freq,float q,float db,int kind=0){
        const double w=2.0*pi*std::min(freq/sr,.465f);
        double c=std::cos(w),s=std::sin(w)/(2*q),g=kind?1:lin(.5f*db);
        const double inv=1/(1+s/g);
        a1=float(-2*c*inv);a2=float((1-s/g)*inv);
        if(kind==0){b0=float((1+s*g)*inv);b1=a1;b2=float((1-s*g)*inv);}
        else {b0=b2=float(.5*(1-kind*c)*inv);b1=2*kind*b0;}
    }
};
}
