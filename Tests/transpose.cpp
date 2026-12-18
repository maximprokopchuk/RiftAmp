#include "../Source/Engine.h"
#include <cstdio>
#include <stdexcept>

namespace {
constexpr double tau=6.283185307179586;
using Audio=std::vector<float>;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

// Measure the strongest spectral line independently of the shifter. A 1.5 s
// Hann window starts 0.5 s into the tone. All test tones fit in the analysis band.
double dominant(const Audio& x,int sr,double target,double radius){
    const int stride=sr/1200;
    std::vector<double> y;
    for(int i=sr/2;i<int(x.size());i+=stride)
        y.push_back(x[i]*(1.-std::cos(tau*(i-sr/2)/(x.size()-sr/2))));
    auto power=[&](double f){
        const double s=std::sin(tau*f*stride/sr),c=std::cos(tau*f*stride/sr);
        double re=0,im=0,a=1,b=0;
        for(auto v:y){
            re+=a*v;im+=b*v;
            const double z=a*c-b*s;b=a*s+b*c;a=z;
        }
        return re*re+im*im;
    };
    double best=0,f0=0;
    for(double f=std::max(5.,target-radius);f<=target+radius;f+=.25){
        double p=power(f);if(p>best){best=p;f0=f;}
    }
    require(best>1.e-10,"no spectral peak");
    const double l=power(f0-.25),r=power(f0+.25);
    return f0+.125*(r-l)/std::max(1.e-25,2*best-l-r);
}
double ripple(const Audio& x,int sr,double target){
    const int cycle=int(std::lround(sr/target));
    double lo=1.e10,hi=0;
    for(int i=sr/2;i+cycle<=int(x.size());i+=sr/250){
        double energy=0;
        for(int j=0;j<cycle;++j)energy+=x[i+j]*x[i+j];
        lo=std::min(lo,energy);hi=std::max(hi,energy);
    }
    return 10*std::log10(hi/lo);
}
struct Stats{
    std::vector<double> errors,ripples;
    void add(double cents,double db){
        errors.push_back(std::abs(cents));ripples.push_back(db);
    }
    void report(const char* label){
        std::sort(errors.begin(),errors.end());std::sort(ripples.begin(),ripples.end());
        auto m=errors.size()/2;
        std::printf("%s (%zu) | abs cents median/max %.3f / %.3f | ripple dB median/max %.3f / %.3f\n",
            label,errors.size(),(errors[m-1]+errors[m])*.5,errors.back(),
            (ripples[m-1]+ripples[m])*.5,ripples.back());
    }
};
void sweep(){
    Stats stats[2];
    for(int sr:{44100,48000,96000})for(float level:{.003f,.24f})
    for(double hz:{40.,55.,61.7354,1.5/.022,73.4162,82.4069,98.,110.})
    for(int st:{-12,-7,-2,-1,2,7,12}){
        const float ratio=std::exp2(st/12.f);
        const double target=hz*ratio;
        Audio dry(2*sr),out(2*sr);
        for(int i=0;i<2*sr;++i)dry[i]=float(level*std::sin(tau*hz*i/sr));
        for(int mode=0;mode<2;++mode){
            rift::Pitch shifter;shifter.prepare(float(sr));shifter.lowTune=mode!=0;
            for(int i=0;i<2*sr;++i)out[i]=shifter.tick(dry[i],ratio);
            const auto peak=dominant(out,sr,target,36.);
            const double cents=1200*std::log2(peak/target),db=ripple(out,sr,target);
            stats[mode].add(cents,db);
            if(sr==48000&&level>.1f&&st==-2)
                std::printf("%7.3f Hz -2 mode %d | target %.3f peak %.3f | %+.3f cents | %.3f dB\n",
                    hz,mode,target,peak,cents,db);
            if(mode==0 && std::abs(hz-68.18)<.01 && st==-2)
                require(db>15,"missing reproducible classic cancellation");
        }
    }
    stats[0].report("Classic");stats[1].report("Low Tune");
    require(stats[1].errors.back()<2 && stats[1].ripples.back()<.5,"steady note degraded");
}
void plucks(){
    constexpr int sr=48000;
    for(int mode=0;mode<2;++mode){
        rift::Pitch p;p.prepare(sr);p.lowTune=mode!=0;
        Audio y(2*sr);
        double worst=0;
        // Re-use the same running shifter across notes, shift direction changes
        // and a large level change. Each pluck has a soft pick and five partials.
        for(int st:{-2,-7,5})for(double hz:{40.,55.,61.7354,82.4069,110.}){
            const auto ratio=std::exp2(st/12.f);
            for(int i=0;i<2*sr;++i){
                const double t=double(i)/sr;
                double x=0;
                for(int h=1;h<=5;++h)
                    x+=std::sin(tau*hz*h*t+.17*h)*std::exp(-t*(.8+.35*h))/h;
                y[i]=p.tick(float(x*std::min(1.,t/.001)*(hz<60?.01:.24)),ratio);
            }
            const auto cents=1200*std::log2(dominant(y,sr,hz*ratio,10.)/(hz*ratio));
            worst=std::max(worst,std::abs(cents));
        }
        std::printf("15 changing plucks mode %d | max abs cents %.3f\n",mode,worst);
        if(mode)require(worst<2.,"decaying note error");
    }
}
void attacks(){
    for(int st:{-12,-7,-2,2,12}){
        rift::Pitch a,b;a.prepare(48000);b.prepare(48000);b.lowTune=true;
        const float ratio=std::exp2(st/12.f);
        int hit=0,lo=9999,hi=0;
        // The probe is intentionally too short for a confident period estimate.
        for(int burst=0;burst<100;++burst){
            int onset=-1;
            for(int i=0;i<6433;++i){
                float x=(i>=200&&i<296)?float(.25*std::sin((i-200)*tau/48)):0;
                float y=a.tick(x,ratio);
                require(b.tick(x,ratio)==y,"unpitched attack differs from classic");
                if(onset<0&&std::abs(y)>.05f)onset=i-200;
            }
            if(onset>=0){hit++;lo=std::min(lo,onset);hi=std::max(hi,onset);}
        }
        std::printf("Burst %+3d | %d/100 at 20%% threshold | %.2f..%.2f ms\n",st,hit,lo/48.,hi/48.);
    }
}
Audio amp(int sr,int block,int preset,int st,bool low,double hz,int n){
    rift::Engine e;e.prepare(sr);e.setLowTune(low);
    auto v=rift::preset(preset);v[rift::transpose]=float(st);
    Audio x(n);
    for(int i=0;i<n;++i)x[i]=float(.09*std::sin(tau*hz*i/sr));
    for(int i=0;i<n;i+=block)e.process(x.data()+i,nullptr,std::min(block,n-i),v);
    return x;
}
void engine(){
    constexpr int sr=48000;
    for(double hz:{55.,1.5/.022,82.4069}){
        // Low Tide is a stock Lead preset with -2 st. Measure the region of
        // the fundamental only, because the amp intentionally adds harmonics.
        const auto target=hz*std::exp2(-2./12);
        for(int mode=0;mode<2;++mode){
            Audio y=amp(sr,137,5,-2,mode!=0,hz,2*sr);
            double f=dominant(y,sr,target,10.);
            std::printf("Low Tide %.3f Hz | mode %d | target %.3f | %.3f Hz\n",hz,mode,target,f);
            if(mode)require(std::abs(1200*std::log2(f/target))<2.,"amp fundamental");
        }
    }
    for(int rate:{44100,48000,96000}){
        const auto ref=amp(rate,512,0,-7,true,55.,rate/4);
        for(int block:{32,64,137})require(amp(rate,block,0,-7,true,55.,rate/4)==ref,"host block dependence");
        // Orbital Fuzz engages the octave pedal. Enabling Low Tune must not
        // change it or any other sample with Transpose at zero.
        for(int p:{0,6})require(amp(rate,64,p,0,false,82.4069,rate/5)==
                              amp(rate,64,p,0,true,82.4069,rate/5),"amp zero transpose changed");
    }
}
void changes(){
    for(int sr:{8000,32000,44100,48000,96000,192000,384000}){
        rift::Pitch p;p.prepare(float(sr));
        const int steps[]={0,-12,-7,7,12,-2,0,-1,1,0};
        const auto* address=p.ring.data.data();
        for(int section=0;section<10;++section){
            float ratio=std::exp2(steps[section]/12.f);
            for(int i=0;i<sr/6;++i){
                p.lowTune=i<sr/8;
                double t=tau*(section*double(sr/6)+i)/sr;
                float x=float(.35*std::sin(55*t)+.18*std::sin(110*t)+.13*std::sin(165*t));
                float y=p.tick(x,ratio);
                require(std::isfinite(y)&&std::abs(y)<.67f,"transition out of range");
                if(ratio==1)require(y==x,"zero must pass the current sample exactly");
            }
        }
        require(address==p.ring.data.data(),"buffer moved");
    }
}
}
int main(){
    sweep();plucks();attacks();changes();engine();
    std::puts("Transpose, octave isolation, host buffers and bypass OK");
}
