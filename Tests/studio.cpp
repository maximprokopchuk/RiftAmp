#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace rift;
using Audio=std::vector<float>;
double energy(const Audio& a,int offset=0){
    double sum=0;
    for(int i=offset;i<int(a.size());++i)sum+=double(a[i])*a[i];
    return sum;
}
Audio room(StudioSettings s,int side=0){
    StudioRoom r;
    r.prepare(48000,side);
    r.update(s,1);
    Audio out(72000);
    for(int i=0;i<int(out.size());++i)out[i]=r.tick(i==0?1:0);
    return out;
}
void timing(){
    StudioSettings s;
    assert(energy(room(s))==0);
    for(float width:{2.f,5.f,14.f}){
        s.early=100;s.size=width;s.ambience=0;s.damping=0;
        auto a=room(s),b=room(s,1);
        auto first=[](const Audio& x){
            return int(std::find_if(x.begin(),x.end(),[](float v){return std::abs(v)>1.e-6f;})-x.begin());
        };
        assert(std::abs(first(a)-48000*(.001f+width*.39f/343.f))<=1);
        assert(first(b)>first(a));
        assert(energy(a,6000)<1.e-11);
        s.damping=100;auto dull=room(s);
        assert(energy(dull)<.3*energy(a));
        s.early=0;s.ambience=100;s.damping=30;
        auto y=room(s);
        assert(first(y)>first(b)&&energy(y,6000)>1.e-7);
        assert(energy(y,60000)<1.e-7);
        s.ambience=50;
        assert(std::abs(energy(y)/energy(room(s))-4)<.001);
    }
}
void stability(){
    StudioSettings s;
    for(int rate:{8000,44100,96000,384000}){
        StudioRoom r;
        r.prepare(float(rate),0);
        for(int n=0;n<rate;++n){
            if(n%64==0){
                s.size=n%128?2:14;s.early=100;s.ambience=100;s.damping=0;
                r.update(s,.6f);
            }
            const auto v=r.tick(.3f*std::sin(.035f*n));
            assert(std::isfinite(v)&&std::abs(v)<5);
        }
        r.update({},1);
        assert(!r.enabled());
        r.update(s,1);
        for(int n=0;n<rate/4;++n)assert(r.tick(0)==0);
    }
}
Audio render(StudioSettings s,float blend=0,bool cab=true){
    rift::Engine e;e.prepare(48000);
    PowerSettings p;p.ribbonPosition=p.dynamicPosition;p.studio=s;e.setPower(p);
    auto v=preset(0);v[mic]=blend;v[cabinet]=cab;v[gate]=-90;v[output]=-15;
    Audio out(12000);
    for(int i=0;i<5000;i++)out[i]=.046f*std::sin(i*.1f)+.024f*std::cos(i*.54f);
    e.process(out.data(),nullptr,int(out.size()),v);
    return out;
}
void mics(){
    StudioSettings s;
    std::array<Audio,4> heard;
    for(int m=0;m<4;++m){
        s.micA=s.micB=m;
        heard[m]=render(s);
        auto second=render(s,10);
        for(int i=0;i<int(second.size());++i)assert(std::abs(second[i]-heard[m][i])<.00001f);
        for(int j=0;j<m;++j)assert(heard[j]!=heard[m]);
        s.micB=(m+1)%4;
        assert(heard[m]==render(s));
    }
    s={};s.early=65;s.ambience=30;
    assert(render(s)!=heard[0]);
    assert(render(s,0,false)==render({},0,false));
    s.micA=12;s.micB=-1;s.early=std::nanf("");s.ambience=-10;
    assert(render(s)==heard[0]);
}
}
int main(){
    timing();stability();mics();
    puts("Studio early arrivals, diffuse decay, damping, stereo field and four mic choices OK");
}
