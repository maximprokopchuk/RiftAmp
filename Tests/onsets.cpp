#include "../Source/Engine.h"
#include <cstdio>
#include <cassert>
#include <chrono>
using namespace rift;
int main(){
    using clock=std::chrono::steady_clock;
    auto start=clock::now();
    double span=0;
    for(int sr:{44100,48000,96000}){
        const int stride=sr/8+17,n=sr/25+stride*4;
        for(int amp=0;amp<headCount; ++amp){
            std::vector<float> events(n,0),reference;
            for(int j=0;j<4;++j)events[sr/25+j*stride]=.12f;
            auto v=preset(8);
            for(int block:{32,64,128,512}){
                Engine e;e.prepare(sr);e.setHead(amp);
                auto sound=events;span+=double(n)/sr;
                for(int pos=0;pos<n;pos+=block)e.process(sound.data()+pos,nullptr,std::min(block,n-pos),v);
                if(reference.empty())reference=sound;
                assert(sound==reference);
                int worst=0;
                for(int j=0;j<4;++j){
                    int pos=sr/25+j*stride,end=pos+sr/32;
                    float peak=0;for(int i=pos;i<end;++i)peak=std::max(peak,std::abs(sound[i]));
                    assert(peak>1.e-4f);
                    int at=pos;while(at<end&&std::abs(sound[at])<peak*.10f)++at;
                    worst=std::max(worst,at-pos);
                }
                assert(worst<sr/1000);
                if(block==64)std::printf("%d %s   latest 10%% onset %.3f ms\n",sr,headNames[amp],worst*1000./sr);
            }
        }
    }
    std::printf("Fixed controls, four host block sizes, identical samples. Rendered %.2fs in %.2fs.\n",
                span,std::chrono::duration<double>(clock::now()-start).count());
}
