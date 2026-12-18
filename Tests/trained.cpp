// Run python3 Tools/train.py --demo -o build-out/trained.nam --force first.
#include "../Source/Nam.h"
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc,char** argv){
    const char* path=argc>1?argv[1]:"build-out/trained.nam";
    std::ifstream file(path,std::ios::binary);
    if(!file){std::cerr<<"Missing demo model "<<path<<"\n";return 1;}
    const std::string bytes(std::istreambuf_iterator<char>(file),{});
    rift::Nam model;
    std::string error;
    if(!model.load(bytes.data(),bytes.size(),48000,error)){
        std::cerr<<"Cannot load the trained model: "<<error<<"\n";return 1;
    }
    if(model.modelRate()!=48000||model.latencySamples()!=0||model.tick(0)!=0){
        std::cerr<<"Unexpected training rate, latency or silence response\n";return 1;
    }
    // Regenerate the held-out phrase through an independent reference using
    // scalar recurrences. None of these samples are used for fitting.
    constexpr double tau=6.283185307179586;
    double fast=0,slow=0,energy=0,residual=0,peak=0;
    for(int i=0;i<48000;++i){
        const double t=i/48000.0;
        const double x=(.29*std::sin(tau*113*t)+.17*std::sin(tau*261*t)+.07*std::sin(tau*1919*t))
                       *std::exp(-2.2*std::fmod(t*7,1.0));
        const double even=std::tanh(7.5*x);
        const double clipped=.60*std::tanh(6.7*x)+.18*std::tanh(16*x)+.05*even*even;
        fast=.49*clipped+.51*fast;
        slow=.032*clipped+.968*slow;
        const double expected=.54*fast-.18*slow+.15*clipped;
        const double actual=model.tick(float(x));
        peak=std::max(peak,std::abs(actual));
        energy+=expected*expected;
        residual+=(actual-expected)*(actual-expected);
    }
    const double esr=residual/energy;
    std::cout<<"RIFT held-out ESR "<<esr<<" ("<<10*std::log10(esr)<<" dB), output peak "<<peak<<"\n";
    if(!(esr<.001&&peak<1)){std::cerr<<"Synthetic reference mismatch\n";return 1;}
    for(int i=0;i<4800;++i)model.tick(0);
    if(std::abs(model.tick(0))>1.e-6f){std::cerr<<"Nonzero output after silence\n";return 1;}
    if(!model.load(bytes.data(),bytes.size(),44100,error)||model.latencySamples()<=0){
        std::cerr<<"Rate conversion failed "<<error<<"\n";return 1;
    }
    double response=0;
    for(int i=0;i<2205;i++){
        const double x=model.tick(float(.1*std::sin(tau*443*i/44100.)));
        response+=x*x;
    }
    if(!(response>1&&response<2205)){std::cerr<<"Invalid converted output\n";return 1;}
    return 0;
}
