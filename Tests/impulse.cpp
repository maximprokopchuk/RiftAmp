#include "../Source/Impulse.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <numeric>
#include <random>

using namespace rift::ir;
using Bytes=std::vector<std::uint8_t>;
using Signal=std::vector<float>;

static void put(Bytes& b,std::uint32_t value,int n=4){
    for(int i=0;i<n;++i)b.push_back(std::uint8_t(value>>(8*i)));
}
static void patch(Bytes& b,std::size_t offset,std::uint32_t value){
    for(int i=0;i<4;++i)b.at(offset+i)=std::uint8_t(value>>(8*i));
}
static Bytes wave(int bits,int channels,bool floating,bool extended,int frames=3){
    Bytes b{'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' '};
    const int format=floating?3:1,width=bits/8;
    put(b,extended?40:16);
    put(b,extended?0xfffe:format,2);
    put(b,channels,2);put(b,48000);
    put(b,48000*width*channels);put(b,width*channels,2);put(b,bits,2);
    if(extended){
        put(b,22,2);put(b,bits,2);put(b,channels==1?4:3);put(b,format);
        b.insert(b.end(),{0,0,16,0,128,0,0,170,0,56,155,113});
    }
    b.insert(b.end(),{'J','U','N','K',1,0,0,0,42,0,'d','a','t','a'});
    put(b,frames*channels*width);
    for(int i=0;i<frames;++i)for(int c=0;c<channels;++c){
        const int halfUnits=(i+c)%3-2;
        if(floating){
            float sample=.5f*halfUnits;
            std::uint32_t word;
            std::memcpy(&word,&sample,sizeof word);
            put(b,word);
        }else put(b,std::uint32_t(halfUnits)<<(bits-2),width);
    }
    patch(b,4,std::uint32_t(b.size()-8));
    return b;
}

static void testDecode(){
    Impulse ir;std::string error;
    for(int channels:{1,2})for(int bits:{16,24,32})for(bool ext:{false,true})for(bool fp:{false,true}){
        if(fp&&bits!=32)continue;
        auto b=wave(bits,channels,fp,ext);
        assert(decode(b.data(),b.size(),ir,error)&&error.empty());
        assert(ir.sampleRate==48000&&ir.left==Signal({-1.f,-.5f,0.f}));
        if(channels==1)assert(ir.right.empty());
        else assert(ir.right==Signal({-.5f,0.f,-1.f}));
        if(b.size()%2){
            b.push_back(0);patch(b,4,std::uint32_t(b.size()-8));
            assert(decode(b.data(),b.size(),ir,error));
        }
    }
    auto b=wave(16,1,false,false,9600);
    assert(decode(b.data(),b.size(),ir,error)&&ir.left.size()==9600);
    auto reject=[&](const Bytes& bytes){
        assert(!decode(bytes.data(),bytes.size(),ir,error));
        assert(!error.empty()&&ir.left.size()==9600&&ir.left.front()==-1.f);
    };
    assert(!decode(nullptr,100,ir,error));
    assert(!decode(b.data(),maxBytes+1,ir,error));
    reject(wave(16,1,false,false,9601));
    reject(wave(16,3,false,false));
    reject(wave(8,1,false,false));
    reject(wave(16,2,false,false,0));
    b=wave(16,1,false,false);
    std::fill(b.end()-6,b.end(),0);reject(b);
    for(unsigned offset:{0,4,8,12,16,20,22,24,28,32,34,40,46,50}){
        b=wave(16,1,false,false);patch(b,offset,0xffffffffu);reject(b);
    }
    b=wave(24,2,false,true);
    for(std::size_t n=0;n<b.size();++n){
        if(n>=8)patch(b,4,std::uint32_t(n-8));
        assert(!decode(b.data(),n,ir,error)&&!error.empty());
    }
    patch(b,4,std::uint32_t(b.size()-8));
    b[44]=12;reject(b);
    b=wave(32,1,false,true);
    b[38]=24; // Left-aligned PCM, 24 valid bits stored in 32.
    assert(decode(b.data(),b.size(),ir,error)&&ir.left==Signal({-1.f,-.5f,0.f}));
    b=wave(16,1,false,false,9600);
    assert(decode(b.data(),b.size(),ir,error));
    b=wave(32,1,true,true);
    for(unsigned bad:{0x7f800000u,0xff800000u,0x7fc00000u,0x7f7fffffu}){
        patch(b,b.size()-4,bad);reject(b);
    }
    puts("PCM/float mono and stereo, extensible formats, malformed chunks and import limits OK");
}

static void testResample(){
    Impulse x{44100,Signal(4410),Signal(4410)};
    x.left[441]=.25f;x.right[882]=-.75f;
    const auto same=resample(x,44100);
    assert(same.left==x.left&&same.right==x.right);
    for(int rate:{8000,32000,44100,48000,88200,96000,192000}){
        auto y=resample(x,rate);
        assert(y.sampleRate==rate&&y.left.size()==std::size_t(rate/10)&&y.right.size()==y.left.size());
        assert(std::max_element(y.left.begin(),y.left.end())-y.left.begin()==rate/100);
        assert(std::min_element(y.right.begin(),y.right.end())-y.right.begin()==rate/50);
        assert(std::abs(std::accumulate(y.left.begin(),y.left.end(),0.)-.25)<1.e-5);
        assert(std::abs(std::accumulate(y.right.begin(),y.right.end(),0.)+.75)<1.e-5);
    }
    assert(resample(x,std::numeric_limits<double>::quiet_NaN()).left.empty());
    x.right.clear();assert(resample(x,48000).right.empty());
    x.sampleRate=96000;
    for(double f:{1000.,36000.}){
        for(int i=0;i<int(x.left.size());i++)
            x.left[i]=float(std::sin(2*detail::pi*f*i/96000));
        auto y=resample(x,48000);
        for(int i=100;i<int(y.left.size())-100;++i){
            const double expected=f<24000?2*std::sin(2*detail::pi*f*i/48000):0;
            assert(std::abs(y.left[i]-expected)<.0001);
        }
    }
    puts("Resampling preserves FIR gain and timing, attenuates out-of-band tones OK");
}

static Signal randomData(std::size_t n,float scale=1.f){
    std::mt19937 rng(unsigned(n)+17u);
    std::uniform_real_distribution<float> next(-scale,scale);
    Signal v(n);for(auto& x:v)x=next(rng);
    return v;
}
static void testConvolution(){
    Convolver conv;
    assert(conv.tick(1)==0);
    double maxError=0;
    for(int size:{1,2,63,127,128,129,255,256,257,511,640,1023,2205,9600,19200}){
        auto impulse=randomData(size,1.f/std::sqrt(float(size)));
        auto audio=randomData(size<1200?1027:2009);
        conv.prepare(impulse);
        for(int t=0;t<int(audio.size())+size+129;++t){
            const float actual=conv.tick(t<int(audio.size())?audio[t]:0.f);
            double expected=0;
            for(int j=std::max(0,t-int(audio.size())+1);j<=std::min(t,size-1);++j)
                expected+=double(impulse[j])*audio[t-j];
            assert(std::isfinite(actual));
            if(!t)assert(actual==impulse[0]*audio[0]);
            maxError=std::max(maxError,std::abs(actual-expected));
        }
    }
    assert(maxError<1.e-5);
    auto longest=randomData(76800);
    conv.prepare(longest);
    for(std::size_t i=0;i<longest.size();++i)
        assert(std::abs(conv.tick(i==0?1.f:0.f)-longest[i])<1.e-5f);
    for(int i=0;i<543;++i)conv.tick(1);
    conv.reset();
    for(int i=0;i<1024;++i)assert(conv.tick(0)==0);
    assert(conv.tick(1)==longest[0]);
    conv.prepare({});
    for(int i=0;i<1024;++i)assert(conv.tick(1)==0);
    printf("No block delay. Max absolute error vs direct convolution %.3g\n",maxError);
}
static void benchmark(int rate,int ms){
    const int taps=rate*ms/1000;
    const auto impulse=randomData(taps,1.f/std::sqrt(float(taps)));
    const auto noise=randomData(rate);
    Convolver l,r;
    l.prepare(impulse);r.prepare(impulse);
    const auto start=std::chrono::steady_clock::now();
    double total=0;
    for(int i=0;i<rate;++i)total+=l.tick(noise[i])+r.tick(noise[rate-1-i]);
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    printf("%d Hz, %d ms stereo IR, one second rendered in %.2f ms (sum %.3g)\n",rate,ms,elapsed*1000,total);
}
int main(){
    testDecode();
    testResample();
    testConvolution();
    for(int rate:{44100,48000,96000,192000}){
        benchmark(rate,20);benchmark(rate,200);
    }
}
