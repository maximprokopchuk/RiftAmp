#include "../Source/Nam.h"
#include <array>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <sstream>
#include <iomanip>

using rift::Nam;
static void check(bool result,const std::string& msg) {
    if (!result) throw std::runtime_error(msg);
}
static void prepare(Nam& n,const std::string& text,int sr=48000) {
    std::string error;
    if (!n.load(text.data(),text.size(),sr,error)) throw std::runtime_error(error);
    check(error.empty(),"unexpected warning");
}
static std::string identity(int sr) {
    return R"({"version":"0.5.4","architecture":"Linear","sample_rate":)"+std::to_string(sr)
        +R"(,"config":{"receptive_field":1,"bias":false},"weights":[1]})";
}
static void converters() {
    const double tau=6.283185307179586;
    for (int host:{32000,44100,48000,88200,96000,192000})
        for (int model:{32000,44100,48000,96000,192000}) {
            Nam n;
            prepare(n,identity(model),host);
            const int d=n.latencySamples();
            check(n.modelRate()==model && (d==0)==(host==model),"rate metadata");
            float peak=0; int index=-1;
            for (int i=0;i<512;++i) {
                float y=std::abs(n.tick(i==0?1.f:0.f));
                if (y>peak) {peak=y;index=i;}
            }
            check(index==d,"converter impulse alignment");
            double error=0;
            for (int i=0;i<8192;++i) {
                double y=n.tick(float(std::sin(tau*997*i/host)));
                if (i>=512) error=std::max(error,std::abs(y-std::sin(tau*997*(i-d)/host)));
            }
            check(error<.001,"passband or phase drift");
            if (host==96000 && model==48000) {
                double stop=0;
                for (int i=0;i<4096;++i) {
                    double y=n.tick(float(std::sin(tau*35000*i/host)));
                    if (i>=512) stop=std::max(stop,std::abs(y));
                }
                check(stop<.002,"resampler alias rejection");
            }
        }
}
static const std::string wave=R"({
 "version":"0.5.0","architecture":"WaveNet",
 "config":{"head":null,"head_scale":0.02,"layers":[
 {"input_size":1,"condition_size":1,"channels":1,"head_size":1,"kernel_size":2,
  "dilations":[2],"activation":"Tanh","gated":false,"head_bias":false},
 {"input_size":1,"condition_size":1,"channels":1,"head_size":1,"kernel_size":1,
  "dilations":[1],"activation":"Tanh","gated":true,"head_bias":true}]},
 "weights":[2,0.2,0.3,0.1,0.4,0.5,0.6,0.7,
            1,0.1,0.2,0.3,0.4,0.5,0.6,0,0,0.8,0.05,0.9]})";
static void architectures() {
    Nam n;
    prepare(n,wave);
    check(n.modelRate()==48000,"legacy model rate");
    double prev=0,older=0;
    for (int i=0;i<320;++i) {
        const double x=((i*43)%31-15)/16.;
        const double v=std::tanh(.4*older+x+.1);
        const double state=2*x+.5*v+.6;
        const double gate=1/(1+std::exp(-(.2*state+.4+.6*x)));
        const double z=std::tanh(.1*state+.3+.5*x)*gate;
        const double y=.9*(.8*(.7*v+z)+.05);
        check(std::abs(n.tick(float(x))-y)<1.e-6,"WaveNet residual, dilation, gate or head");
        older=prev;prev=x;
    }
    prepare(n,R"({"version":"0.5.4","architecture":"LSTM","config":{"num_layers":1,"input_size":1,
               "hidden_size":1},"weights":[0,0,0,0,1,0.25,0,0,0,0,0,0,0,0,1,0]})");
    double c=0,h=0;
    for (int i=0;i<128;++i) {
        float x=(i%7==0?.5f:-.25f);
        c=.5*c+.5*std::tanh(x+.25*h); h=.5*std::tanh(c);
        check(std::abs(n.tick(x)-h)<1.e-6,"LSTM gates");
    }
    prepare(n,R"({"version":"0.5.4","architecture":"Linear","config":{"receptive_field":3,
                "bias":true},"weights":[0.75,-0.5,0.25,0.125]})");
    for (float y:{.875f,-.375f,.375f,.125f})
        check(n.tick(y==.875f?1.f:0.f)==y,"FIR order and bias");
}
static void failures() {
    Nam n;
    std::string error;
    prepare(n,identity(48000));
    auto reject=[&](std::string value,double rate=48000.) {
        check(!n.load(value.data(),value.size(),rate,error) && !error.empty(),"corrupt model accepted");
        check(n.tick(.25f)==.25f,"failed replacement lost current model");
    };
    reject("{}");reject(wave.substr(0,wave.size()-1));reject(wave+" {}");
    reject("{\"array\":"+std::string(100,'[')+std::string(100,']')+"}");reject(std::string("{\0}",3));
    reject(wave,384000);reject(wave,0);reject(wave,std::numeric_limits<double>::quiet_NaN());
    for (auto edit:std::array<std::pair<std::string,std::string>,12>{{
        {"WaveNet","ConvNet"},{"0.5.0","1.0.0"},{"0.9]","0.9,1]"},{"0.9]","null]"},
        {"0.9]","1e38]"},{"0.9]","999999999999999999999999]"},{"0.9]","1e99999]"},{"0.05,0.9]","0.05]"},{"[2]","[0]"},{"[2]","[2147483647]"},
        {"Tanh","Bogus"},{"\"input_size\":1","\"input_size\":2"}
    }}) {
        auto changed=wave;changed.replace(changed.find(edit.first),edit.first.size(),edit.second);
        reject(changed);
    }
    check(!n.load(nullptr,1,48000,error),"null data");
    check(!n.load(wave.data(),8388609,48000,error),"file size cap");
    check(n.tick(std::numeric_limits<float>::quiet_NaN())==0.f,"non-finite sample");
}
// Synthetic weights for the four classic WaveNet dimensions. No captured
// weights or audio. The independent NumPy checkpoints use this exact formula.
static std::string topology(int channels,int weights) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s<<R"({"version":"0.5.4","architecture":"WaveNet","config":{"head_scale":0.02,"layers":[)";
    for (int j=0;j<2;++j) {
        if (j) s<<',';
        s<<R"({"condition_size":1,"kernel_size":3,"activation":"Tanh","gated":false,)"
         <<R"("channels":)"<<(j?channels/2:channels)<<R"(,"input_size":)"<<(j?channels:1)
         <<R"(,"head_size":)"<<(j?1:channels/2)<<R"(,"head_bias":)"<<(j?"true":"false")
         <<R"(,"dilations":[)";
        if (channels!=16 && j) s<<"128,256,512,";
        s<<"1,2,4,8,16,32,64";
        if (channels==16 || j) s<<",128,256,512";
        s<<"]}";
    }
    s<<R"(]},"weights":[)"<<std::setprecision(12);
    for (int i=0;i<weights-1;++i) s<<((3*i*i+37*i+7)%131-65)/256.<<',';
    s<<"0.5]}";
    return s.str();
}
using Expected=std::array<double,9>;
static void compare(const std::string& model,const char* name,Expected expected) {
    Nam n;
    prepare(n,model);
    constexpr int frames[]={0,1,16,63,511,1023,2048,4095,8191};
    double error=0;
    for (int i=0,j=0;i<=8191;++i) {
        float y=n.tick(float((i*73+17)%263-131)/1024.f);
        if (i==frames[j]) {error=std::max(error,std::abs(y-expected[j]));++j;}
    }
    std::cout<<name<<" peak checkpoint error "<<error<<"\n";
    check(error<5.e-6,"external model mismatch");
}
// Optional external fixtures from NeuralAmpModelerCore 98e6836.
static void reference(const std::string& dir,const char* name,Expected expected) {
    std::ifstream f(dir+"/"+name+".nam",std::ios::binary);
    check(bool(f),std::string("missing ")+name);
    compare(std::string(std::istreambuf_iterator<char>(f),{}),name,expected);
}
int main(int argc,char** argv) {
    architectures();failures();converters();
    compare(topology(16,13802),"Standard",{-.389205545,-.397081316,-.392747462,-.393985391,
        -.407492042,-.398943543,-.415720671,-.424025893,-.420583695});
    compare(topology(12,6554),"Lite",{-.0809429735,-.0779382437,-.0728287995,-.0718311518,
        -.0739099681,-.0865066200,-.0788242966,-.0770534575,-.0771320909});
    compare(topology(8,3026),"Feather",{.229256958,.234695524,.235115677,.236528128,
        .241553456,.228951961,.238246471,.240392759,.239020348});
    compare(topology(4,842),"Nano",{-.105982460,-.103632785,-.102445535,-.101972662,
        -.099324189,-.106815197,-.102698371,-.100892082,-.101662159});
    if (argc>1) {
        reference(argv[1],"wavenet",{.00241959747,-.00579416566,-.0808510855,-.0565571189,
                                       -.0866591334,.0508821942,-.0250225514,-.0526852794,-.0602579638});
        reference(argv[1],"wavenet_a1_standard",{-.0953794196,.169167072,-.252357751,-.078625448,
                                      -.06498795,-.275481433,.230858281,-.188640043,-.07504905});
        reference(argv[1],"A2",{-.00076404575,.00573234074,-.0238247644,-.0261820033,
                                  .00721392967,-.00635451172,-.0151661392,-.00976237003,.00879981648});
        reference(argv[1],"lstm",{-.00763121247,-.00451999903,-.00133624673,-.00046411157,
                                    .00550562143,-.00777864456,-.00104013085,.0018453002,.00020524859});
    }
    std::cout<<"NAM models, rejection, replacement and 30 rate pairs OK\n";
}
