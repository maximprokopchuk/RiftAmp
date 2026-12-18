#include "../Source/ParallelRig.h"
#include <cassert>
#include <cstdlib>
#include <new>
#include <cstdio>
#include <thread>

static thread_local bool inProcess=false;
void* operator new(std::size_t n){
    if(inProcess)std::abort();
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}

using namespace rift;
using Block=std::array<float,1025>;
static Block signal(int ch){
    Block b;
    for(int i=0;i<int(b.size());i++)b[i]=.09f*std::sin((ch?233:110)*2*pi*i/48000.f);
    return b;
}
static void checkParallel(int rate,bool stereo,bool monoIn,int test){
    Engine a,refA,refB;ParallelRig parallel;
    a.prepare(rate);refA.prepare(rate);refB.prepare(rate);parallel.prepare(rate);
    ParallelState s;
    s.on=test!=0;
    s.values[chorus]=1;s.values[delay]=1;
    s.head=int(Head::Caldera);s.route.move(6,10);s.toggle(Route::Gate);
    s.panA=45;s.panB=-65;s.blend=30;
    s.solo=test==1?1:(test==2||test==5)?2:0;
    s.invert=test==4;
    if(test==1||test==2||test==5)s.panA=s.panB=0;
    const bool advanced=test!=6;
    auto values=preset(8);
    if(test==7)values[power]=0;
    assert(parallel.configure(s));
    assert(s.active(Route::Gate)==false);
    assert(parallel.enabled()==s.on);
    auto l=signal(0),r=signal(1);
    auto x=l,y=r,u=l,v=r;
    refB.setHead(s.head);refB.setRoute(s.route,nullptr,0);
    int delayFrames=test==5?48:0;
    for(int i=0;i<int(l.size());){
        int n=std::min(int(l.size())-i,i==0?37:i==37?12:512);
        refA.process(x.data()+i,stereo?y.data()+i:nullptr,n,values,monoIn,1.f);
        refB.process(u.data()+i,stereo?v.data()+i:nullptr,n,s.values,monoIn,1.f);
        inProcess=true;
        parallel.process(a,l.data()+i,stereo?r.data()+i:nullptr,n,values,monoIn,1.f,2,false,delayFrames,advanced);
        inProcess=false;
        i+=n;
    }
    float energy=0;
    for(int c=0;c<(stereo?2:1);c++)
        for(int i=0;i<int(l.size());i++){
            const float aa=c?y[i]:x[i];
            const float bb=i<delayFrames?0:(c?v:u)[i-delayFrames];
            const float out=c?r[i]:l[i];
            assert(std::isfinite(out)&&std::abs(out)<.98f);
            energy+=out*out;
            if(test==0||test==1||test==6||test==7)assert(out==aa);
            else if(test==2||test==5)assert(out==bb);
            else{
                float aaGain=stereo&&!c?.55f:1,bbGain=stereo&&c?.35f:1;
                float want=.7f*aaGain*aa+(s.invert?-.3f:.3f)*bbGain*bb;
                assert(std::abs(out-want)<.000001f);
            }
        }
    assert(energy>.00001f);
}
int main(){
    for(int rate:{44100,48000,96000}){
        for(int test=0;test<8;test++){
            checkParallel(rate,true,false,test);
            checkParallel(rate,true,true,test);
            checkParallel(rate,false,true,test);
        }
    }
    ParallelRig parallel;Engine engine;engine.prepare(48000);parallel.prepare(48000);
    ParallelState s;
    s.on=true;assert(parallel.configure(s));
    s.values[cabType]=99;assert(!parallel.configure(s));
    s.values[cabType]=0;s.blend=NAN;assert(!parallel.configure(s));
    assert(parallel.settings().blend==50);
    auto a=preset(0);
    std::thread writer([&]{
        for(int i=0;i<20000;i++){
            s.on=i%2;s.values[channel]=i%3;
            s.blend=float(i%101);s.head=i%headCount;
            s.route.move(i%12,(i*7)%12);
            assert(parallel.configure(s));
        }
    });
    for(int i=0;i<800;i++){
        auto input=signal(i%2);
        inProcess=true;
        parallel.process(engine,input.data(),nullptr,91,a,true,0,1<<(i%3),i%2,(i%7)*24,true);
        inProcess=false;
        for(int k=0;k<91;k++)assert(std::isfinite(input[k])&&std::abs(input[k])<.98f);
    }
    writer.join();
    // Changing the active mixer or bypass mode must not leave B in the dry path.
    s.on=true;s.solo=2;s.blend=100;s.head=0;s.route={Route::standard,0,true};
    assert(parallel.configure(s));
    auto input=signal(0);
    inProcess=true;
    parallel.process(engine,input.data(),nullptr,int(input.size()),a,true,0,2,false,0,true);
    parallel.process(engine,input.data(),nullptr,int(input.size()),a,true,0,2,false,0,false);
    inProcess=false;
    assert(parallel.enabled());
    std::puts("Parallel lanes: 72 mono/stereo renders, NAM sample delay, balance, polarity, concurrent updates, allocation-free process OK");
}
