#include "../Source/PracticeAudio.h"
#include <cassert>
#include <cstdio>

using namespace rift::practice;
static constexpr double pi=3.14159265358979323846;
static std::unique_ptr<Track> tone(int rate,double hz){
    auto t=std::make_unique<Track>();t->sr=rate;
    for(int i=0;i<2*rate;++i){
        float sample=float(.25*std::sin(2*pi*hz*i/rate));
        t->data.push_back({sample,-.5f*sample});
    }
    return t;
}
static void checkTrack(int rate,int out,int speed,int shift){
    Player p;p.prepare(out);p.load(tone(rate,440));p.playing=true;p.tempo=speed;p.pitch=shift;
    float last=0;
    int frames=0,crossings=0;
    double energy=0;
    const int duration=int(std::round(2.*out*100/speed));
    const int start=out/4,end=duration-out/4;
    while(p.playing&&frames<out*5){
        float l[113]{},r[113]{};
        p.mix(l,r,113,out);
        for(int i=0;i<113;++i,++frames){
            assert(std::isfinite(l[i])&&std::abs(l[i]*.5f+r[i])<1.e-6f);
            if(frames>=start&&frames<end){
                if(l[i]>0.f&&last<=0.f)++crossings;
                energy+=l[i]*l[i];
            }
            last=l[i];
        }
    }
    double measured=double(crossings)*out/(end-start),target=440*std::exp2(shift/12.);
    std::printf("%d to %d Hz, %d%%, %+d st: %.1f Hz (expected %.1f), %.3f seconds\n",
        rate,out,speed,shift,measured,target,double(frames)/out);
    assert(std::abs(measured-target)<3.&&std::abs(frames-duration)<=114&&energy>.0005*(end-start));
    p.repeat=true;p.seek=.999f;p.playing=true;
    float l[512]{},r[512]{};
    p.mix(l,r,512,out);assert(p.playing&&p.position<.1f);
    p.playing=false;p.seek=.4f;p.mix(l,r,512,out);assert(std::abs(p.position-.4f)<1.e-5f);
    p.load(tone(32000,880));assert(!p.playing);
}
static void checkFiltering(){
    Player p;p.prepare(48000);
    // 38 kHz would fold back to 10 kHz at half of the source's rate.
    p.load(tone(96000,38000));p.playing=true;
    float l[2048]{},r[2048]{};p.mix(l,r,2048,48000);
    for(int i=128;i<2048;++i)assert(std::abs(l[i])<.0002f);
}
static void checkLoop(){
    Looper loop;loop.prepare(48000);
    float l[1024]{},r[1024]{};
    loop.snapToBar=true;
    loop.setBarOffset(1700);loop.request(Action::pedal);loop.process(l,r,1024,true);
    assert(loop.waiting&&loop.mode==Mode::empty);
    loop.setBarOffset(676);loop.process(l,r,1024,true);
    assert(!loop.waiting&&loop.mode==Mode::recording&&loop.frames==348);
    loop.setBarOffset(127);loop.request(Action::pedal);loop.process(l,r,256,true);
    assert(loop.mode==Mode::playing&&loop.frames==475&&loop.cursor==129);
    loop.setBarOffset(2000);loop.request(Action::pedal);loop.process(l,r,128,true);
    assert(loop.waiting);loop.setBarOffset(1872);loop.request(Action::pedal);loop.process(l,r,128,true);
    assert(!loop.waiting&&loop.mode==Mode::playing);
    loop.request(Action::clear);loop.process(l,r,128,true);loop.snapToBar=false;
    loop.request(Action::pedal);loop.process(l,r,1024,false);assert(loop.mode==Mode::empty);
    l[125]=.5f;r[125]=-.2f;
    loop.request(Action::pedal);loop.process(l,r,1024,true);assert(loop.mode==Mode::recording);
    l[125]=r[125]=0;
    loop.request(Action::pedal);loop.process(l,r,1024,true);
    assert(loop.mode==Mode::playing&&loop.frames==1024&&std::abs(l[125]-.4f)<1.e-6f);
    l[125]=-.25f;r[125]=.1f;
    loop.request(Action::pedal);loop.process(l,r,1024,true);assert(loop.mode==Mode::dubbing);
    l[125]=r[125]=0;
    loop.request(Action::pedal);loop.process(l,r,1024,true);assert(loop.mode==Mode::playing);
    assert(std::abs(l[125]-.2f)<1.e-6f&&std::abs(r[125]+.08f)<1.e-6f);
    loop.request(Action::stop);loop.process(l,r,1024,true);assert(loop.mode==Mode::stopped);
    loop.request(Action::play);loop.process(l,r,75,false);assert(loop.cursor==75);
    loop.prepare(48000);assert(loop.frames==1024&&loop.mode==Mode::stopped);
    loop.request(Action::clear);loop.process(l,r,128,false);assert(loop.mode==Mode::empty&&!loop.frames);
    loop.request(Action::pedal);
    for(int i=0;i<2813;++i)loop.process(l,r,1024,true);
    assert(loop.mode==Mode::playing&&loop.frames==48000*60);
    loop.prepare(44100);assert(loop.mode==Mode::empty);
}
static void checkWav(){
    std::uint8_t wav[]={'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
       1,0,1,0,128,187,0,0,0,119,1,0,2,0,16,0,'d','a','t','a',4,0,0,0,0,64,0,128};
    Track t;std::string error;
    assert(t.decode(wav,sizeof wav,error)&&error.empty()&&t.sr==48000&&t.data.size()==2);
    assert(t.data[0].l==.5f&&t.data[0].r==.5f&&t.data[1].l==-1);
    for(size_t n=0;n<sizeof wav;++n)assert(!t.decode(wav,n,error));
    wav[40]=200;assert(!t.decode(wav,sizeof wav,error));
    wav[40]=4;wav[22]=0;assert(!t.decode(wav,sizeof wav,error));
    assert(!t.decode(wav,Track::limitBytes+1,error));
}
int main(){
    checkWav();checkLoop();checkFiltering();
    for(auto rate:{44100,48000,96000}){
        checkTrack(rate,48000,100,0);
        checkTrack(rate,48000,50,0);
        checkTrack(rate,48000,150,0);
        checkTrack(rate,44100,100,12);
        checkTrack(rate,96000,100,-12);
        checkTrack(rate,48000,72,-5);
        checkTrack(rate,48000,120,7);
    }
    std::puts("WAV bounds, stereo loop, overdub, transport, speed and pitch OK");
}
