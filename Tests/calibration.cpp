#include "../Source/Calibration.h"
#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>

using Cal=rift::InputCalibration;
using Samples=std::vector<float>;

static Cal::Report scan(int sr,int block,const Samples& x,const Samples* right=nullptr){
    Cal c;c.prepare(sr);
    const auto id=c.start();
    for(int i=0;i<int(x.size());i+=block){
        int n=std::min(block,int(x.size())-i);
        c.process(x.data()+i,right?right->data()+i:nullptr,n);
        auto r=c.read(id);
        if(i+n<sr*10)assert(r.progress!=Cal::ready);
    }
    return c.read(id);
}
static Samples tone(int rate,float db){
    Samples x(10*rate);
    for(int i=0;i<int(x.size());i++)x[i]=rift::lin(db)*(i%2?1.f:-1.f);
    return x;
}
int main(){
    for(int sr:{32000,44100,48000,88200,96000,192000,48001}){
        auto x=tone(sr,-30);
        for(int block:{1,64,137,512,1024}){
            if(block==1 && sr!=48000)continue;
            auto r=scan(sr,block,x);
            assert(r.progress==Cal::ready && r.trimTenths==60);
        }
        auto zero=Samples(x.size());
        assert(scan(sr,127,zero,&x).trimTenths==60);
        assert(scan(sr,511,x,&zero).trimTenths==60);
        for(auto& q:zero)q=.4f;
        assert(scan(sr,511,zero).progress==Cal::insufficient);
        assert(scan(sr,79,tone(sr,-50)).trimTenths==90);
        assert(scan(sr,518,tone(sr,-8)).trimTenths==-120);
        assert(scan(sr,63,tone(sr,-24)).trimTenths==0);
        printf("%d Hz mono, stereo, bounds and ten-second timing OK\n",sr);
    }
    auto x=tone(48000,-30);
    std::fill_n(x.data(),48000*7,0.f);
    x[2]=.2f;
    assert(scan(48000,101,x).trimTenths==60);
    x[2]=.8f;
    assert(scan(48000,101,x).trimTenths==9);
    x[2]=1.f;
    assert(scan(48000,101,x).progress==Cal::clipping);
    x[2]=std::numeric_limits<float>::quiet_NaN();
    assert(scan(48000,101,x).progress==Cal::invalid);
    x=tone(48000,-60);
    assert(scan(48000,64,x).progress==Cal::insufficient);
    x=tone(48000,-30);
    Cal c;c.prepare(48000);
    auto id=c.start();c.process(x.data(),nullptr,479999);
    assert(c.read(id).progress==99);
    c.cancel();auto next=c.start();
    assert(next!=id && !c.current(id) && c.read(next).token==0);
    c.process(x.data(),nullptr,1);
    assert(c.read(next).progress==0);
    c.process(x.data()+1,nullptr,479999);
    assert(c.read(next).progress==Cal::ready);
    assert(c.gainDb(-3.f)==-3.f);
    c.preview(next,true);assert(c.gainDb(-3.f)==6.f);
    c.preview(next,false);assert(c.gainDb(-3.f)==-3.f);
    c.preview(next,true);c.prepare(44100);assert(c.gainDb(-3.f)==-3.f);
    auto v=rift::preset(0);
    rift::Engine a,b;a.prepare(48000);b.prepare(48000);
    auto u=tone(48000,-36),w=u;
    a.process(u.data(),nullptr,2048,v,true,6.f);
    v[rift::input]=6;b.process(w.data(),nullptr,2048,v,true);
    assert(u==w);
    a.prepare(48000);v[rift::power]=0;
    w=u;a.process(w.data(),nullptr,2048,v,true,9.f);
    for(int i=0;i<2048;i++)assert(std::abs(u[i]-w[i])<1.e-6f);
    puts("Reject, pause, peak safety, cancel, retry, A/B, input gain and bypass OK");
}
