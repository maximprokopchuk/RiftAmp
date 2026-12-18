#include "../Source/Engine.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <random>

namespace {
using namespace rift;
using Block=std::array<float,4096>;
Block inputBlock(float rate){
    Block b;
    for(int i=0;i<int(b.size());++i){
        float t=2*pi*i/rate;
        float attack=(i%790)<240?1.f:.14f;
        b[i]=.048f*attack*(std::sin(91*t)+.6f*std::sin(380*t)+.45f*std::sin(3200*t));
    }
    return b;
}
struct Bypass : ExternalPath{
    float model(float x,int)noexcept override{return x*.4f;}
    float cabinetSignal(float x,int,float,float)noexcept override{return .4f*x;}
};
Block render(int sr,int head,int quality,const PowerSettings& settings,float blend=3.2f,
             int model=2,ExternalPath* path=nullptr,bool stock=false,int originalCab=0){
    Engine engine;engine.prepare(sr);engine.setHead(head);engine.setQuality(quality);
    if(!stock)engine.setPower(settings);
    engine.setRoute({},path,.5f);
    auto v=preset(0);v[cabType]=originalCab;
    v[gate]=-90;v[channel]=float(model);v[mic]=blend;v[output]=-15;
    auto b=inputBlock(float(sr));engine.process(b.data(),nullptr,int(b.size()),v);
    for(auto x:b)assert(std::abs(x)<.98f && std::isfinite(x));
    return b;
}
void different(const Block& a,const Block& b){
    // A gain-only change cannot affect this normalized difference.
    double aa=0,ab=0,bb=0;
    for(int i=0;i<int(a.size());++i){
        aa+=a[i]*a[i];ab+=a[i]*b[i];bb+=b[i]*b[i];
    }
    assert(aa>1e-8 && bb>1e-8 && std::abs(ab)/std::sqrt(aa*bb)<.999998);
}
void knobs(){
    for(int head=0;head<headCount;++head){
        for(int ch=0;ch<3;++ch){
            auto run=[=](const PowerSettings& p){return render(48000,head,2,p,3.2f,ch);};
            const auto stock=run({});
            assert(stock==render(48000,head,2,{},3.2f,ch,nullptr,true));
            for(auto key:{&PowerSettings::sag,&PowerSettings::bias,&PowerSettings::resonance,&PowerSettings::response}){
                PowerSettings a,b;
                a.*key=0;b.*key=10;different(run(a),run(b));
            }
            std::array<Block,4> families;
            for(int i=0;i<4;i++){
                PowerSettings p;p.tube=i;families[i]=run(p);
                for(int j=0;j<i;++j)different(families[j],families[i]);
            }
        }
    }
}
void checkCabinet(){
    std::array<Block,6> voices;
    for(int v=0;v<6;++v){
        auto run=[v](const PowerSettings& settings,float blend=3.2f){
            return render(48000,1,2,settings,blend,2,nullptr,false,v<3?v:0);
        };
        PowerSettings p;p.voice=v<3?0:v-2;
        voices[v]=run(p);
        for(int j=0;j<v;++j)different(voices[j],voices[v]);
        for(int r=0;r<2;++r){
            auto start=run(p,r?10:0);
            auto clean=run(p,r?0:10);
            for(auto change:{r?&PowerSettings::ribbonPosition:&PowerSettings::dynamicPosition,
                             r?&PowerSettings::ribbonDistance:&PowerSettings::dynamicDistance}){
                auto moved=p;moved.*change=40;
                different(start,run(moved,r?10:0));
                auto muted=run(moved,r?0:10);
                for(std::size_t k=0;k<muted.size();++k)assert(std::abs(clean[k]-muted[k])<1e-5f);
            }
        }
    }
    Bypass external;
    PowerSettings nonDefault;
    external.hasModel=true;nonDefault.tube=2;nonDefault.bias=0;nonDefault.sag=9;
    assert(render(48000,3,2,{},3,2,&external)==render(48000,3,2,nonDefault,3,2,&external));
    external.hasModel=false;external.hasCab=true;
    nonDefault={};nonDefault.voice=1;nonDefault.dynamicDistance=26;
    assert(render(48000,3,2,{},3,2,&external)==render(48000,3,2,nonDefault,3,2,&external));
}
void propagation(){
    // An extra 34.3 cm of travel should add 1 ms at 343 m/s.
    constexpr int n=512;
    std::vector<float> base[12],out(n);
    for(auto& c:base){c.resize(n);c[0]=1;}
    for(bool ribbon:{false,true}){
        auto impulse=[&](float position,float cm){
            MicPair pair;pair.prepare(n);
            PowerSettings p;
            (ribbon?p.ribbonDistance:p.dynamicDistance)=cm;
            (ribbon?p.ribbonPosition:p.dynamicPosition)=position;
            pair.update(p,0,ribbon?10:0,48000,n,base,out);
            return out;
        };
        auto far=impulse(50,36.3f);
        assert(std::max_element(far.begin(),far.end())==far.begin()+48);
        auto high=[](const std::vector<float>& fir){
            float nyquist=0;
            for(int i=0;i<int(fir.size());i++)nyquist+=i%2?-fir[i]:fir[i];
            return std::abs(nyquist);
        };
        assert(high(impulse(0,2))>high(impulse(100,2)));
    }
}
void stress(){
    PowerSettings bad;
    bad.bias=std::numeric_limits<float>::quiet_NaN();bad.tube=42;bad.voice=-1;
    bad.dynamicDistance=std::numeric_limits<float>::infinity();
    assert(render(48000,2,2,bad)==render(48000,2,2,{}));
    for(int rate:{8000,32000,44100,48000,96000,192000,384000}){
        Engine engine;engine.prepare(rate);
        auto b=inputBlock(float(rate)),c=b;
        for(int n=0;n<24;n++){
            PowerSettings p{n%4,(n/3)%4,float(n%11),float(n/2),float(10-n%11),0,100,0,40,40};
            engine.setPower(p);engine.setQuality(1<<(n%3));engine.setHead(n%5);
            auto v=preset(n%numPresets);v[power]=n?1.f:0.f;
            const auto original=b;
            engine.process(b.data(),c.data(),int(b.size()),v);
            if(!n)for(std::size_t i=0;i<b.size();++i)assert(std::abs(b[i]-original[i])<1.e-6f);
            for(float x:b)assert(std::isfinite(x)&&std::abs(x)<.98f);
            b=inputBlock(float(rate));
        }
    }
}
}
int main(){
    knobs();puts("Five heads, three channels and four tube families OK");
    propagation();checkCabinet();puts("Six cabinets, two independent mics and external bypass OK");
    stress();puts("8 to 384 kHz, rapid changes, invalid parameters and bypass OK");
}
