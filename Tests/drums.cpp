#include "../Source/Drums.h"
#include <iostream>
#include <cassert>
#include <fstream>
#include <set>
int main(int argc,char** argv){
    using namespace rift;
    Drums d;float a[1024]{},b[1024]{};
    for(int rate:{44100,48000,96000}){
        std::set<long long> fingerprints;
        for(int p=0;p<numGrooves;p++){
            d.prepare(rate);double energy=0;
            const int bpm=180;
            for(int t=0;t<rate*3;){
                int n=std::min(rate*3-t,137+(t%871));
                std::fill_n(a,n,0.f);std::fill_n(b,n,0.f);
                d.mixInto(a,b,n,true,p,bpm,75);
                t+=n;
                assert(d.position()==int((t-1)*double(bpm)/(rate*15.0))%32 || std::abs(std::remainder((t-1)*double(bpm)/(rate*15.0),1.))<1e-8);
                for(int i=0;i<n;++i){assert(std::abs(a[i])<1&&std::abs(b[i])<1);energy+=a[i]*a[i]+b[i]*b[i];}
            }
            assert(energy>1);fingerprints.insert((long long)(energy*1000));
            d.mixInto(a,nullptr,1024,false,p,bpm,75);
            assert(d.position()==-1);
        }
        assert(fingerprints.size()==numGrooves);
        std::cout<<rate<<" Hz: 13 distinct patterns, timing and stop OK\n";
    }
    if(argc>1){
        std::ofstream out(argv[1],std::ios::binary);
        int tempos[]={124,166,190,126,100,182,178,150,76,165,120,110,120};
        for(int p:{0,1,3,4,5,7}){
            d.prepare(48000);
            int length=int(48000*480./tempos[p]);
            for(int t=0;t<length;t+=512){
                int n=std::min(512,length-t);
                std::fill_n(a,n,0.f);std::fill_n(b,n,0.f);
                d.mixInto(a,b,n,true,p,tempos[p],73);
                for(int i=0;i<n;++i){
                    float f=std::min(1.f,(length-t-i)/480.f);
                    a[i]*=f;b[i]*=f;
                    out.write((char*)&a[i],4);out.write((char*)&b[i],4);
                }
            }
        }
    }
}
