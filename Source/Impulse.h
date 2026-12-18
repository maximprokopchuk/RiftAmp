#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace rift::ir {
struct Impulse {
    int sampleRate=0;
    std::vector<float> left,right; // Mono has an empty right channel.
};
inline constexpr std::size_t maxBytes=4*1024*1024;
inline constexpr int maxMilliseconds=200;

namespace detail {
using Byte=std::uint8_t;
inline unsigned read16(const Byte* p) noexcept {
    return unsigned(p[0])|(unsigned(p[1])<<8);
}
inline std::uint32_t read32(const Byte* p) noexcept {
    return read16(p)|(std::uint32_t(read16(p+2))<<16);
}
inline bool validRate(double rate) noexcept {return rate>=8000 && rate<=384000;}
inline std::size_t maxFrames(unsigned rate) noexcept {return rate*maxMilliseconds/1000u;}
inline constexpr double pi=3.14159265358979323846;
}

// Offline only. Validate all RIFF spans before allocating channel data.
// A failed import leaves the previously loaded impulse intact.
inline bool decode(const void* bytes,std::size_t length,Impulse& out,std::string& error) {
    using namespace detail;
    auto fail=[&](const char* reason){error=reason;return false;};
    if(!bytes||length<44)return fail("Incomplete WAV file.");
    if(length>maxBytes)return fail("Choose an IR file up to 4 MiB.");
    auto* p=static_cast<const Byte*>(bytes);
    if(std::memcmp(p,"RIFF",4)||std::memcmp(p+8,"WAVE",4)||read32(p+4)!=length-8)
        return fail("Expected a complete RIFF/WAVE file.");

    const Byte *fmt=nullptr,*data=nullptr;
    std::size_t fmtSize=0,dataSize=0;
    for(std::size_t pos=12;pos<length;){
        if(length-pos<8)return fail("Incomplete WAV chunk header.");
        const auto* tag=p+pos;
        const std::size_t size=read32(tag+4);
        pos+=8;
        if(size>length-pos)return fail("Truncated WAV chunk.");
        if(!std::memcmp(tag,"fmt ",4)){
            if(fmt)return fail("Duplicate WAV format.");
            fmt=p+pos;fmtSize=size;
        }else if(!std::memcmp(tag,"data",4)){
            if(data)return fail("Multiple audio chunks are unsupported.");
            data=p+pos;dataSize=size;
        }
        pos+=size;
        // A final odd-sized 24-bit mono chunk can lack its optional pad byte.
        if((size&1u)&&pos<length)++pos;
    }
    if(!fmt||fmtSize<16||!data||!dataSize)return fail("Missing WAV format or audio.");
    unsigned type=read16(fmt),channels=read16(fmt+2),rate=read32(fmt+4);
    unsigned bits=read16(fmt+14),validBits=bits;
    if(channels!=1&&channels!=2)return fail("Choose a mono or stereo cabinet IR.");
    if(!validRate(rate))return fail("Choose a sample rate from 8 to 384 kHz.");
    if(fmtSize==17||(fmtSize>=18&&read16(fmt+16)>fmtSize-18))return fail("Invalid WAV format size.");
    if(type==0xfffe){ // WAVE_FORMAT_EXTENSIBLE, PCM or IEEE float subtype GUID
        constexpr Byte suffix[]={0,0,16,0,128,0,0,170,0,56,155,113};
        if(fmtSize<40||read16(fmt+16)<22||std::memcmp(fmt+28,suffix,sizeof suffix))
            return fail("Invalid extensible WAV format.");
        type=read32(fmt+24);
        validBits=read16(fmt+18);
        if(!validBits||validBits>bits||(type==3&&validBits!=32))
            return fail("Invalid WAV bit depth.");
    }
    if(!(type==1&&(bits==16||bits==24||bits==32)) && !(type==3&&bits==32))
        return fail("Choose PCM 16, 24 or 32-bit, or float32 WAV.");
    const auto stride=channels*(bits/8);
    if(read16(fmt+12)!=stride||read32(fmt+8)!=rate*stride||dataSize%stride)
        return fail("Invalid WAV frame alignment.");
    const auto count=dataSize/stride;
    if(count>maxFrames(rate))return fail("Choose a cabinet IR of 200 ms or shorter.");

    Impulse result;
    result.sampleRate=int(rate);
    result.left.resize(count);
    if(channels==2)result.right.resize(count);
    float peak=0;
    const auto sign=std::uint32_t(1)<<(bits-1);
    const auto mask=~std::uint32_t(0)<<(bits-validBits);
    for(std::size_t i=0;i<count;++i){
        for(unsigned c=0;c<channels;++c,data+=bits/8){
            float sample;
            if(type==3){
                const auto word=read32(data);
                static_assert(sizeof word==sizeof sample);
                std::memcpy(&sample,&word,sizeof sample);
                if(!std::isfinite(sample)||std::abs(sample)>64)
                    return fail("Invalid or extreme float sample in IR.");
            }else{
                auto word=std::uint32_t(read16(data));
                if(bits>=24)word|=std::uint32_t(data[2])<<16;
                if(bits==32)word|=std::uint32_t(data[3])<<24;
                word&=mask; // valid PCM bits are left-aligned in the container
                const auto value=std::int64_t(word)-((word&sign)?(std::int64_t(1)<<bits):0);
                sample=float(value)/float(sign);
            }
            (c?result.right:result.left)[i]=sample;
            peak=std::max(peak,std::abs(sample));
        }
    }
    if(peak<1.e-12f)return fail("The impulse contains no usable signal.");
    out=std::move(result);
    error.clear();
    return true;
}

// Offline, symmetric Blackman-windowed sinc. Keep t=0 at the original first
// sample. The rate ratio preserves impulse area (filter gain), with no peak
// normalisation or added group delay. Outside the source, taps are zero.
inline Impulse resample(const Impulse& src,double rate) {
    using namespace detail;
    if(!validRate(rate)||!validRate(src.sampleRate)||src.left.empty()
       ||src.left.size()>maxFrames(src.sampleRate)
       ||(!src.right.empty()&&src.right.size()!=src.left.size()))return {};
    const int target=int(std::lround(rate));
    if(target==src.sampleRate)return src;
    const double ratio=double(src.sampleRate)/target;
    const double cutoff=std::min(1.,1./ratio);
    constexpr int lobes=48;
    const double radius=lobes/cutoff;
    const auto converted=(std::uint64_t(src.left.size())*target+src.sampleRate-1)/src.sampleRate;
    const int n=std::min(int(maxFrames(target)),int(converted));
    Impulse result;
    result.sampleRate=target;
    result.left.resize(n);
    const bool stereo=!src.right.empty();
    if(stereo)result.right.resize(n);
    for(int i=0;i<n;++i){
        const double center=i*ratio;
        const int lo=std::max(0,int(std::ceil(center-radius)));
        const int hi=std::min(int(src.left.size())-1,int(std::floor(center+radius)));
        double l=0,r=0;
        for(int j=lo;j<=hi;++j){
            const double a=pi*(center-j)*cutoff;
            const double cosWin=std::cos(a/lobes);
            const double window=.34+.5*cosWin+.16*cosWin*cosWin;
            const double w=(std::abs(a)<1.e-12?1.:std::sin(a)/a)*window;
            l+=w*src.left[j];
            if(stereo)r+=w*src.right[j];
        }
        result.left[i]=float(l*cutoff*ratio);
        if(stereo)result.right[i]=float(r*cutoff*ratio);
    }
    return result;
}

// Uniform overlap-add tail. Its first tap starts one partition late, so the
// next output block can be computed immediately after the current input block.
// A direct FIR handles the first partition with no block delay.
class Convolver {
    static constexpr int block=128,fftSize=2*block,bins=block+1;
    struct Spectrum {
        std::array<float,bins> re{},im{};
    };
    std::array<float,block> head{},tail{},overlap{},cosine{},sine{};
    std::array<float,fftSize> history{},re{},im{};
    std::array<int,fftSize> reversed{};
    std::vector<Spectrum> kernels,inputs;
    Spectrum sum;
    int position=0,headSize=0;
    std::size_t slot=0,active=0,partition=0,budget=0;
    void fft(bool inverse) noexcept {
        for(int i=0;i<fftSize;++i){
            const int j=reversed[i];
            if(i<j){std::swap(re[i],re[j]);std::swap(im[i],im[j]);}
        }
        for(int half=1;half<fftSize;half*=2){
            const int stride=block/half;
            for(int start=0;start<fftSize;start+=2*half){
                for(int j=0;j<half;++j){
                    const int a=start+j,b=a+half;
                    const float c=cosine[j*stride],s=inverse?sine[j*stride]:-sine[j*stride];
                    const float r=c*re[b]-s*im[b],k=c*im[b]+s*re[b];
                    re[b]=re[a]-r;im[b]=im[a]-k;
                    re[a]+=r;im[a]+=k;
                }
            }
        }
    }
    void forward(Spectrum& result) noexcept {
        std::fill(re.begin()+block,re.end(),0.f);
        im.fill(0);
        fft(false);
        std::copy_n(re.begin(),bins,result.re.begin());
        std::copy_n(im.begin(),bins,result.im.begin());
    }
    void accumulate(std::size_t p) noexcept {
        const auto& h=kernels[p];
        const auto& x=inputs[slot>=p?slot-p:slot+inputs.size()-p];
        for(int i=0;i<bins;++i){
            sum.re[i]+=h.re[i]*x.re[i]-h.im[i]*x.im[i];
            sum.im[i]+=h.re[i]*x.im[i]+h.im[i]*x.re[i];
        }
    }
    void nextBlock() noexcept {
        for(int i=0;i<block;++i)re[i]=history[block-1-i];
        forward(inputs[slot]);
        accumulate(0);
        if(++slot==inputs.size())slot=0;
        active=std::min(active+1,kernels.size()-1);
        partition=0;
        std::copy_n(sum.re.begin(),bins,re.begin());
        std::copy_n(sum.im.begin(),bins,im.begin());
        sum={};
        for(int i=1;i<block;++i){
            re[fftSize-i]=re[i];
            im[fftSize-i]=-im[i];
        }
        fft(true);
        for(int i=0;i<block;++i){
            tail[i]=overlap[i]+re[i]/fftSize;
            overlap[i]=re[i+block]/fftSize;
        }
    }
public:
    // Invalidate all old spectra without clearing a potentially large delay line.
    void reset() noexcept {
        position=0;slot=active=partition=budget=0;sum={};
        history.fill(0);tail.fill(0);overlap.fill(0);
    }
    // Build off the audio thread, then hand the prepared instance to the renderer.
    void prepare(const std::vector<float>& coeffs){
        reset();
        headSize=int(std::min(coeffs.size(),std::size_t(block)));
        head.fill(0);
        std::copy_n(coeffs.begin(),headSize,head.begin());
        const auto partitions=coeffs.empty()?0:(coeffs.size()-1)/block;
        kernels.assign(partitions,Spectrum{});
        inputs.assign(partitions,Spectrum{});
        if(!partitions)return;
        for(int i=0;i<block;++i){
            const double angle=detail::pi*i/block;
            cosine[i]=float(std::cos(angle));sine[i]=float(std::sin(angle));
        }
        for(int i=0;i<fftSize;++i){
            int index=0;
            for(int bit=1;bit<fftSize;bit*=2)index=2*index+int((i&bit)!=0);
            reversed[i]=index;
        }
        for(std::size_t p=0;p<partitions;++p){
            const auto offset=block*(p+1);
            re.fill(0);
            std::copy_n(coeffs.data()+offset,std::min(coeffs.size()-offset,std::size_t(block)),re.data());
            forward(kernels[p]);
        }
    }
    float tick(float x) noexcept {
        float* h=history.data()+block-1-position;
        h[0]=h[block]=x;
        float result=tail[position];
        if(headSize==block){
            float a=0,b=0,c=0,d=0;
            for(int i=0;i<block;i+=4){
                a+=head[i]*h[i]; b+=head[i+1]*h[i+1];
                c+=head[i+2]*h[i+2]; d+=head[i+3]*h[i+3];
            }
            result+=(a+b)+(c+d);
        }else{
            for(int i=0;i<headSize;++i)result+=head[i]*h[i];
        }
        // Past input spectra are known at block start. Spread those products
        // over all samples so a long tail does not stall one short callback.
        budget+=active;
        while(budget>=block){budget-=block;accumulate(++partition);}
        if(++position==block){
            position=0;
            if(!kernels.empty())nextBlock();
        }
        return result;
    }
};
}
