#pragma once
#include "Beat.h"
#include <atomic>
#include <cmath>

namespace rift {
// Each section references a Drum Studio pattern. The source notes are never
// overwritten by a fill, ending or repeat.
struct DrumSong {
    enum Role {Intro,Verse,Chorus,Bridge,Breakdown,Solo,Ending,Rest,roles};
    static constexpr int limit=16,patternCount=13;
    static constexpr const char* names[]={"Intro","Verse","Chorus","Bridge","Breakdown","Solo","Ending","Rest"};
    static constexpr const char* fills[]={"None","Snare","Toms","Hands & feet"};
    struct Part {
        int role=Verse,pattern=0,bars=2,repeats=1,fill=0;
        int steps()const noexcept{return bars*repeats*16;}
        bool valid()const noexcept{
            return unsigned(role)<roles && unsigned(pattern)<patternCount && bars>=1&&bars<=2 &&
                   repeats>=1 && repeats<=16 && unsigned(fill)<=3;
        }
        unsigned pack()const noexcept{
            return unsigned(role)|(unsigned(pattern)<<4)|(unsigned(bars)<<8)|(unsigned(repeats)<<12)|(unsigned(fill)<<20);
        }
        static Part unpack(unsigned v)noexcept{
            return {int(v&15),int(v>>4&15),int(v>>8&15),int(v>>12&255),int(v>>20)};
        }
    };
    bool enabled=false,follow=false,loop=false;
    int startBar=1,count=6;
    std::array<Part,limit> parts{{
        {Intro,10,1,1,2},{Verse,0,2,2,1},{Chorus,7,2,2,0},
        {Breakdown,4,2,1,3},{Chorus,1,2,1,2},{Ending,8,1,1,0}
    }};
    unsigned header()const noexcept{
        return unsigned(enabled)|(unsigned(follow)<<1)|(unsigned(loop)<<2)|(unsigned(count)<<8)|(unsigned(startBar)<<16);
    }
    bool valid()const noexcept{
        if(count<1||count>limit||startBar<1||startBar>999)return false;
        for(auto& part:parts)if(!part.valid())return false;
        return true;
    }
    int steps(int end=limit)const noexcept{
        int total=0;
        for(int i=0;i<std::min(count,end);++i)total+=parts[i].steps();
        return total;
    }
    bool insert(int index,Part part)noexcept{
        if(count>=limit||index<0||index>count||!part.valid())return false;
        for(int i=count;i>index;--i)parts[i]=parts[i-1];
        ++count;parts[index]=part;return true;
    }
    bool remove(int index)noexcept{
        if(count<2||index<0||index>=count)return false;
        for(int i=index;i<count-1;++i)parts[i]=parts[i+1];
        parts[--count]={};return true;
    }
    struct Position {
        int section=-1,pattern=0,step=0,repeat=0,fill=0;
        bool ending=false,rest=false;
        DrumPhrase shape(DrumPhrase phrase)const noexcept{
            if(rest)return {};
            if(fill){
                DrumPhrase tail;
                tail.apply(DrumPhrase::Fill,fill-1);
                for(int lane=0;lane<DrumPhrase::lanes;++lane)
                    phrase.set(lane,step,tail.get(lane,24+(step&7)));
            }
            if(ending){
                for(int lane=0;lane<DrumPhrase::lanes;++lane)phrase.set(lane,step,0);
                if(step%16==12){
                    phrase.set(DrumPhrase::Kick,step,3);
                    phrase.set(DrumPhrase::Snare,step,3);
                    phrase.set(DrumPhrase::Crash,step,3);
                }
            }
            return phrase;
        }
    };
    Position locate(std::int64_t absolute)const noexcept{
        if(absolute<0)return {};
        if(loop)absolute%=steps();
        for(int i=0;i<count;++i){
            const auto part=parts[i];
            if(absolute<part.steps()){
                const int offset=int(absolute),remaining=part.steps()-offset;
                return {i,part.pattern,offset%(16*part.bars),offset/(16*part.bars),
                        remaining<=8?part.fill:0,part.role==Ending&&remaining<=4,part.role==Rest};
            }
            absolute-=part.steps();
        }
        return {};
    }
};

// Writers are serialized by Drums::editing. An audio callback either picks up
// an entire revision or continues with the last one. No waiting or heap work.
struct SongData {
    static constexpr int words=1+DrumSong::limit;
    using Payload=std::array<unsigned,words>;
    static Payload pack(const DrumSong& song)noexcept{
        Payload result{song.header()};
        for(int i=0;i<DrumSong::limit;++i)result[i+1]=song.parts[i].pack();
        return result;
    }
    static bool unpack(const Payload& data,DrumSong& out)noexcept{
        DrumSong song;
        const auto h=data[0];
        song.enabled=h&1; song.follow=h&2; song.loop=h&4;
        song.count=int(h>>8&255);song.startBar=int(h>>16);
        for(int i=0;i<DrumSong::limit;++i)song.parts[i]=DrumSong::Part::unpack(data[i+1]);
        if(song.header()!=h||!song.valid())return false;
        out=song;return true;
    }
    static unsigned checksum(const Payload& data)noexcept{
        unsigned sum=2166136261u;
        for(auto v:data)sum=(sum^v)*16777619u;
        return sum;
    }
    template<class Stream> static void write(Stream& stream,const DrumSong& song){
        stream.writeInt(0x534e4731); // SNG1
        const auto data=pack(song);
        for(auto v:data)stream.writeInt(int(v));
        stream.writeInt(int(checksum(data)));
    }
    template<class Stream> static DrumSong read(Stream* stream){
        DrumSong song;
        if(!stream||stream->getNumBytesRemaining()<4*(words+2)||stream->readInt()!=0x534e4731)return song;
        Payload data;
        for(auto& v:data)v=unsigned(stream->readInt());
        if(unsigned(stream->readInt())==checksum(data))unpack(data,song);
        return song;
    }
    std::array<std::atomic<unsigned>,words> published{};
    std::atomic<unsigned> revision{0};
    void set(const DrumSong& song)noexcept{
        const auto data=pack(song);
        ++revision;
        for(int i=0;i<words;++i)published[i]=data[i];
        ++revision;
    }
    void poll(DrumSong& target,unsigned& last)const noexcept{
        const unsigned id=revision;
        if(id==last||(id&1))return;
        Payload data;
        for(int i=0;i<words;++i)data[i]=published[i];
        if(id==revision&&unpack(data,target))last=id;
    }
};

struct DrumHost {
    bool present=false,playing=false;
    double bpm=0,ppq=0,loopStart=0,loopEnd=0;
    bool valid()const noexcept{
        return present && bpm>=10 && bpm<=999 && std::abs(ppq)<1.e9;
    }
    bool looping()const noexcept{
        return loopEnd-loopStart>=.0625 && std::abs(loopStart)<1.e9 && std::abs(loopEnd)<1.e9;
    }
};
}
