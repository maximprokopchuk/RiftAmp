#pragma once
#include "PracticeAudio.h"
#include <juce_core/juce_core.h>

namespace rift::practice {
using namespace juce;

// 32-bit float WAVs retain both the instrument's raw level and amp headroom.
// Build a valid header before accepting data, then patch lengths at close.
class TakeFile {
    std::unique_ptr<FileOutputStream> file;
    int channels=0,sr=0;
    bool header(int frames){
        auto& f=*file;
        const int bytes=frames*channels*4;
        return f.setPosition(0)&&f.write("RIFF",4)&&f.writeInt(bytes+50)&&f.write("WAVEfmt ",8)
            &&f.writeInt(18)&&f.writeShort(3)&&f.writeShort(short(channels))
            &&f.writeInt(sr)&&f.writeInt(sr*channels*4)&&f.writeShort(short(channels*4))
            &&f.writeShort(32)&&f.writeShort(0)&&f.write("fact",4)&&f.writeInt(4)
            &&f.writeInt(frames)&&f.write("data",4)&&f.writeInt(bytes);
    }
public:
    bool open(const File& name,int rate,int ch){
        channels=ch;sr=rate;
        if(name.exists())return false;
        file=name.createOutputStream();
        return file&&file->getPosition()==0&&header(0);
    }
    bool write(const float* data,int n){
       #if JUCE_BIG_ENDIAN
        for(int i=0;i<n*channels;++i)if(!file->writeFloat(data[i]))return false;
        return true;
       #else
        return file->write(data,size_t(n)*channels*4);
       #endif
    }
    bool finish(int n){
        if(!header(n))return false;
        file->flush();return file->getStatus().wasOk();
    }
};

class Recorder final : private Thread {
    struct Sample {float di,l,r;};
    static constexpr int capacity=262144,maxFrames=240000000;
    std::vector<Sample> fifo=std::vector<Sample>(capacity);
    std::atomic<int> readPos{0};
    std::atomic<bool> inCapture{false},accepting{false};
    int sr=0;
    File di,wet;
    void run()override{
        TakeFile dry,amp;
        if(!di.getParentDirectory().createDirectory().wasOk()
            ||!dry.open(di,sr,1)||!amp.open(wet,sr,2)){
            accepting=false;result=ResultCode::error;return;
        }
        float d[2048],w[4096];
        int pos=0;
        for(;;){
            // After accepting goes low, drain any in-flight callback before
            // closing the files. Only this worker ever touches the disk.
            const bool more=accepting.load()||inCapture.load();
            const int n=std::min(2048,frames.load()-pos);
            if(!n){if(!more)break;Thread::sleep(4);continue;}
            for(int i=0;i<n;++i){
                auto sample=fifo[(pos+i)%capacity];
                d[i]=sample.di;w[2*i]=sample.l;w[2*i+1]=sample.r;
            }
            if(!dry.write(d,n)||!amp.write(w,n)){
                accepting=false;result=ResultCode::error;break;
            }
            pos+=n;readPos=pos;
        }
        const bool okDry=dry.finish(pos),okWet=amp.finish(pos);
        if(!okDry||!okWet||!pos)result=ResultCode::error;
        else if(result==ResultCode::running)result=ResultCode::saved;
    }
public:
    enum class ResultCode {idle,running,saved,error,full,limit};
    std::atomic<ResultCode> result{ResultCode::idle};
    std::atomic<int> frames{0};
    Recorder():Thread("RIFT WAV recorder"){}
    ~Recorder()override{close();}
    void stop()noexcept{accepting=false;}
    bool recording()const noexcept{return accepting.load();}
    bool busy()const{return isThreadRunning();}
    int sampleRate()const{return sr;}
    void close(){stop();waitForThreadToExit(-1);}
    bool start(const File& folder,int rate){ // UI, after prior take finalized
        if(rate<=0||busy()||inCapture)return false;
        const auto name=Time::getCurrentTime().formatted("RIFT %Y-%m-%d %H-%M-%S ")+Uuid().toString().substring(0,8);
        di=folder.getChildFile(name+" DI.wav");wet=folder.getChildFile(name+" WET.wav");
        sr=rate;frames=0;readPos=0;result=ResultCode::running;accepting=true;
        if(!startThread()){accepting=false;result=ResultCode::error;return false;}
        return true;
    }
    void capture(const float* raw,const float* l,const float* r,int n,int rate)noexcept{
        if(!accepting)return;
        inCapture=true;
        if(accepting){
            const int pos=frames;
            if(!raw||rate!=sr)stop();
            else if(n>maxFrames-pos){result=ResultCode::limit;stop();}
            else if(n>capacity-(pos-readPos.load())){result=ResultCode::full;stop();}
            else{
                for(int i=0;i<n;++i)fifo[(pos+i)%capacity]={raw[i],l[i],r[i]};
                frames=pos+n;
            }
        }
        inCapture=false;
    }
};

struct Session {
    Looper loop;
    Recorder recorder;
    Player player;
    std::atomic<int> rate{0};
    void suspend()noexcept{rate=0;recorder.stop();player.playing=false;loop.suspend();}
    void prepare(int sr){
        suspend();
        sr=std::clamp(sr,8000,384000);
        loop.prepare(sr);player.prepare(sr);rate=sr;
    }
    bool process(const float* raw,float* l,float* r,int n)noexcept{
        const int sr=rate;
        recorder.capture(raw,l,r,n,sr);
        loop.process(l,r,n,raw!=nullptr);
        const bool backing=player.mix(l,r,n,sr);
        const auto mode=loop.mode.load();
        return backing||mode==Mode::playing||mode==Mode::dubbing;
    }
};

// Bounded background read. Keep the current track playable while opening
// its replacement, and leave the old track intact if decoding fails.
class Import final : private Thread {
    File file;
    std::unique_ptr<Track> pending;
    String error;
    void run()override{
        try{readFile();}
        catch(const std::bad_alloc&){error="Insufficient memory. Choose a smaller WAV.";}
    }
    void readFile(){
        FileInputStream stream(file);
        const auto size=stream.openedOk()?stream.getTotalLength():0;
        if(!stream.openedOk()||size<=0||size>int64(Track::limitBytes)){
            error="Cannot open file. Choose a local WAV up to 192 MiB.";return;
        }
        MemoryBlock bytes{size_t(size)};
        if(stream.read(bytes.getData(),int(size))!=size){error="Cannot read the complete file.";return;}
        std::string why;
        auto t=std::make_unique<Track>();
        if(t->decode(bytes.getData(),bytes.getSize(),why))pending=std::move(t);
        else error=String(why);
    }
public:
    Import():Thread("RIFT backing import"){}
    ~Import()override{waitForThreadToExit(-1);}
    bool loading()const{return isThreadRunning();}
    void begin(File f){
        if(loading())return;
        file=std::move(f);error.clear();
        if(!startThread())error="Could not start WAV import.";
    }
    void poll(Player& player,String& name,String& message){
        if(loading())return;
        if(pending){player.load(std::move(pending));name=file.getFileName();message.clear();}
        if(error.isNotEmpty()){message=error;error.clear();}
    }
};
}
