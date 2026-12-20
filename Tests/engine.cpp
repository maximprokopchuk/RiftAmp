#include "../Source/Engine.h"
#include <iostream>
#include <cassert>
#include <random>
#include <chrono>
#include <fstream>
using namespace rift;
int main(int argc,char** argv){
    Engine engine;
    if(argc==4){
        engine.prepare(48000);
        std::ifstream in(argv[2],std::ios::binary);std::ofstream out(argv[3],std::ios::binary);
        float x[512],r[512];auto p=preset(std::atoi(argv[1]));
        while(in){
            in.read((char*)x,sizeof(x));int n=int(in.gcount()/4);
            engine.process(x,r,n,p,true);
            for(int i=0;i<n;++i){out.write((char*)&x[i],4);out.write((char*)&r[i],4);}
        }
        return 0;
    }
    std::mt19937 rnd(73);
    for(int sr: {32000,44100,48000,88200,96000,192000}){
        for(int p=0;p<numPresets;++p){
            engine.prepare(sr);
            auto settings=preset(p);assert(settings[gate]==-90);engine.setHead(presetHead(p));float peak=0;double rms=0;
            float test[1024],right[1024];
            for(int t=0;t<sr/3;){
                const int n=std::min(int(rnd()%1024+1),sr/3-t);
                for(int i=0;i<n;i++)test[i]=.085f*std::sin(2*pi*110*(i+t)/sr)+.027f*std::sin(2*pi*167*(i+t)/sr);
                engine.process(test,right,n,settings,true);
                for(int i=0;i<n;i++){
                    assert(std::isfinite(test[i])&&std::isfinite(right[i])&&std::abs(test[i])<.98f&&std::abs(right[i])<.98f);
                    peak=std::max(peak,std::abs(test[i]));rms+=test[i]*test[i];
                }
                t+=n;
            }
            rms=std::sqrt(rms/(sr/3));assert(rms>.001 && rms<.65);
            if(sr==48000)std::cout<<presets[p]<<" RMS "<<20*log10(rms)<<" peak "<<20*std::log10(peak)<<std::endl;
        }
        std::cout<<sr<<" Hz: "<<numPresets<<"/"<<numPresets<<" ok\n";
    }
    auto settings=preset(0);
    float x[512]{},r[512]{};
    engine.prepare(48000);
    engine.process(x,r,512,settings);for(float s:x)assert(s==0);
    engine.prepare(48000);settings[power]=0;
    for(float& s:x)s=.125f;
    engine.process(x,nullptr,512,settings);for(float s:x)assert(s==.125f);
    engine.prepare(48000);
    for(int block=0;block<500;block++){
        for(int k=0;k<count;k++)settings[k]=(rnd()&1)?spec[k].lo:spec[k].hi;
        settings[power]=1;
        for(int i=0;i<512;i++){x[i]=float(int(rnd()%201)-100)*.022f;r[i]=-x[i];}
        engine.process(x,r,512,settings);
        for(int i=0;i<512;i++)assert(std::isfinite(x[i])&&std::isfinite(r[i])&&std::abs(x[i])<.98f&&std::abs(r[i])<.98f);
    }
    engine.prepare(48000);settings=preset(7);
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<375;i++){
        for(int j=0;j<512;j++)x[j]=std::sin((j+i*512)*.04f)*.1f;
        engine.process(x,r,512,settings,true);
    }
    std::cout<<"4 seconds stereo render: "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s. Silence, bypass and stress OK\n";
}
