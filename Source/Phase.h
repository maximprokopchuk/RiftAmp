#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace rift::ir {
struct Alignment {
    int shiftB=0;        // Positive adds delay to B. Negative can instead delay A.
    bool invertB=false;
    float confidence=0;  // Absolute normalized correlation. Zero means no reliable match.
};

namespace phase_detail {
using Complex=std::complex<double>;

// Offline radix-2 transform. Scaling is included in the correlation normalization.
inline void fft(std::vector<Complex>& x,bool inverse){
    const auto n=x.size();
    for(std::size_t i=1,j=0;i<n;++i){
        std::size_t bit=n/2;
        for(;j&bit;bit>>=1)j^=bit;
        j^=bit;
        if(i<j)std::swap(x[i],x[j]);
    }
    for(std::size_t half=1;half<n;half*=2){
        const auto step=std::polar(1.,(inverse?1.:-1.)*3.14159265358979323846/double(half));
        for(std::size_t i=0;i<n;i+=2*half){
            Complex w{1.,0.};
            for(std::size_t j=i;j<i+half;++j){
                const auto even=x[j],odd=x[j+half]*w;
                x[j]=even+odd;
                x[j+half]=even-odd;
                w*=step;
            }
        }
    }
}

inline double energy(const std::vector<float>& x){
    double sum=0,power=0;
    for(double sample:x){
        if(!std::isfinite(sample))return 0;
        sum+=sample;
        power+=sample*sample;
    }
    // A flat DC recording has no useful arrival time. Preserve single-tap IRs.
    if(x.size()>=8 && sum*sum>=.995*x.size()*power)return 0;
    return power;
}
}

// Compare the two IRs at the session rate, off the audio thread. Zero-padding
// makes this a linear correlation. Normalizing by the energy of the *whole*
// signals prevents a one-sample overlap at a boundary from scoring 100%.
inline Alignment align(const std::vector<float>& leftA,const std::vector<float>& leftB,double sampleRate){
    constexpr std::size_t maxSamples=76800; // 200 ms at 384 kHz
    if(!(sampleRate>=8000 && sampleRate<=384000) || leftA.empty() || leftB.empty() ||
        leftA.size()>maxSamples || leftB.size()>maxSamples)return {};
    const double a2=phase_detail::energy(leftA),b2=phase_detail::energy(leftB);
    if(a2<1e-20 || b2<1e-20)return {};

    // One forward transform carries both real sequences. Recover the two
    // spectra from conjugate bins, then invert A * conj(B).
    std::size_t n=1;
    while(n<leftA.size()+leftB.size()-1)n*=2;
    using phase_detail::Complex;
    std::vector<Complex> x(n);
    const double scaleA=1./std::sqrt(a2),scaleB=1./std::sqrt(b2);
    for(std::size_t i=0;i<leftA.size();++i)x[i].real(leftA[i]*scaleA);
    for(std::size_t i=0;i<leftB.size();++i)x[i].imag(leftB[i]*scaleB);
    phase_detail::fft(x,false);
    for(std::size_t k=0;k<=n/2;++k){
        const auto mirror=(n-k)%n;
        const auto other=std::conj(x[mirror]);
        const auto a=(x[k]+other)*.5;
        const auto b=(x[k]-other)*Complex(0,-.5);
        x[k]=a*std::conj(b);
        x[mirror]=std::conj(x[k]);
    }
    phase_detail::fft(x,true);
    const double norm=1./double(n);
    const int first=1-int(leftB.size()),last=int(leftA.size())-1;
    auto correlation=[&](int lag){
        return x[std::size_t(lag<0?int(n)+lag:lag)].real()*norm;
    };
    // Search all valid lags. A stronger peak outside the allowed window
    // should not turn into a correction at the edge of that window.
    double peak=0,runnerUp=0;
    int offset=0;
    double previous=0;
    for(int lag=first;lag<=last;++lag){
        const double current=std::abs(correlation(lag));
        const double next=lag<last?std::abs(correlation(lag+1)):0.;
        if(current>=previous && current>=next){
            if(current>peak){
                runnerUp=peak;
                peak=current;
                offset=lag;
            }else runnerUp=std::max(runnerUp,current);
        }
        previous=current;
    }
    if(std::abs(offset)>sampleRate*.02 || peak<.5 ||
       (peak<.99999 && runnerUp>=.98*peak))return {};
    return {offset,correlation(offset)<0,float(std::min(1.,peak))};
}

// Prepare copies of the original coefficients, never the active convolver.
// A common delay and polarity for L/R preserve the stereo mic relationship.
inline void apply(std::vector<float>& left,std::vector<float>& right,int shift,bool invert){
    const int frames=std::clamp(shift,-7680,7680); // 20 ms at the highest supported rate
    auto adjust=[&](std::vector<float>& samples){
        if(samples.empty())return;
        if(frames>0)samples.insert(samples.begin(),std::size_t(frames),0.f);
        if(frames<0)samples.erase(samples.begin(),samples.begin()+std::min(samples.size(),std::size_t(-frames)));
        if(invert)for(auto& sample:samples)sample=-sample;
    };
    adjust(left);
    if(&left!=&right)adjust(right);
}
}
