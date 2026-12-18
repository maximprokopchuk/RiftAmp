#include "../Source/Tuner.h"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using rift::Tuner;
static void check(bool result,const std::string& msg){
    if(!result)throw std::runtime_error(msg);
}
static double hzFor(double midi){return 440.*std::exp2((midi-69.)/12.);}
static double worst=0;
static void pitch(int rate,int block,int key,double offset,int mode){
    Tuner t;t.prepare(rate);t.enable(true);
    const double hz=hzFor(key+offset*.01);
    std::vector<float> left(block),right(block);
    for(int start=0;start<rate/3;start+=block){
        for(int i=0;i<block;++i){
            const double sec=double(start+i)/rate,a=6.283185307179586*sec*hz+.23;
            float v=mode==0?.1f*float(std::sin(a)):float(.12*std::exp(-2.2*sec)*
                (.55*std::sin(a)+std::sin(2*a+.4)+.44*std::sin(3*a)+.19*std::sin(5*a)));
            left[i]=mode==2?0.f:v;
            right[i]=-v;
        }
        t.push(left.data(),mode<=1?nullptr:right.data(),block);
    }
    const auto p=t.read();
    const double err=std::abs(p.cents-offset);
    if(p.midi!=key||err>1.5){
        std::cerr<<rate<<" Hz, "<<block<<" frames, mode "<<mode<<" expected "<<hz
                 <<" got "<<p.hz<<" Hz, "<<p.midi<<" "<<p.cents<<" cents\n";
        throw std::runtime_error("pitch or note mismatch");
    }
    worst=std::max(worst,err);
    if(key==69)check(p.octave()==4&&std::string(p.name())=="A","note label");
    if(key==30)check(p.octave()==1&&std::string(p.name())=="F#","low F#");
}
// A short pluck covering every semitone from A0 through E6. The partials
// decay at different rates, have slight stiffness and settle in pitch.
static void plucks(){
    double maxError=0;
    for(int rate:{32000,44100,48000,88200,96000}){
        Tuner t;
        std::vector<float> input(rate/5);
        for(int key=21;key<=88;++key){
            const auto hz=hzFor(key);
            t.prepare(rate);t.enable(true);
            for(size_t i=0;i<input.size();++i){
                const auto sec=i/double(rate);
                double y=0;
                for(int h=1;h<=8 && hz*h<rate*.5;++h){
                    const double amp=std::exp(-sec*(2+h*.65))*std::sin(.275*h)/h;
                    y+=amp*std::sin(6.28318530718*(hz*h-.6*sec)*sec*std::sqrt(1.+.00003*h*h));
                }
                input[i]=float(.4*y);
            }
            t.push(input.data(),nullptr,int(input.size()));
            const auto p=t.read();
            check(p.midi==key && std::abs(p.cents)<3.f,"inharmonic string");
            maxError=std::max(maxError,double(std::abs(p.cents)));
        }
    }
    std::cout<<"340 decaying plucks, worst error "<<maxError<<" cents\n";
}
int main(){
    for(int sr:{32000,44100,48000,88200,96000,192000}){
        int i=0;
        for(int key:{21,23,26,28,30,33,35,38,40,45,50,55,59,64,69,76,88}){
            const int block[]={32,64,127,256,512,1024};
            pitch(sr,block[i++%6],key,0.,0);
            pitch(sr,137,key,-22.3,1);
            pitch(sr,512,key,34.8,2);
            pitch(sr,64,key,-2.8,3);
        }
    }
    std::cout<<"408 pitch checks, worst error "<<worst<<" cents\n";
    plucks();
    Tuner t; t.prepare(48000);
    std::vector<float> v(12000);
    for(int i=0;i<int(v.size());++i)v[i]=float(.1*std::sin(6.283185307179586*i/48000*110));
    const auto before=v;
    auto push=[&](){t.push(v.data(),nullptr,int(v.size()));};
    push();check(!t.enabled()&&t.read().hz==0,"inactive");
    t.enable(true); push();
    check(v==before&&t.read().midi==45,"dry signal unchanged");
    t.enable(false);t.enable(true);check(t.read().hz==0,"no stale reading on reopen");
    push();t.prepare(44100);check(t.read().hz==0&&t.enabled(),"rate change");
    t.prepare(48000);push();
    for(float level:{0.f,.2f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
        std::fill(v.begin(),v.end(),level);push();
        check(t.read().hz==0,"silence, DC or invalid input");
    }
    std::mt19937 rng(21);
    for(auto& s:v)s=std::uniform_real_distribution<float>(-.2f,.2f)(rng);
    push();check(t.read().hz==0,"white noise");
    v=before;
    std::thread audio([&]{for(int j=0;j<100;j++)push();});
    for(int j=0;j<100;++j){
        if(j%5==1){t.enable(false);t.enable(true);}
        auto p=t.read();check(p.hz==0||p.midi==45,"concurrent reader");
    }
    audio.join();
    std::cout<<"Dry input, silence, DC, invalid audio, noise, reopening and concurrent access OK\n";
}
