#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>

namespace rift {
// Measures elapsed processing time against the actual audio block duration.
// In standalone the practice mixer runs between the guitar and drum stages.
// No audio samples, device names, network or filesystem access are involved.
class Diagnostics {
public:
    using Clock=std::chrono::steady_clock;
    struct Report {
        double rate=0;
        int frames=0,latency=0,input=-1,output=-1,quality=1,pedals=0;
        bool offline=false;
        double elapsed=0,average=0,peak=0;
        std::uint64_t blocks=0,over=0;
        double budget()const noexcept{return rate>0?1000.*frames/rate:0.;}
        double load()const noexcept{return budget()>0?100.*elapsed/budget():0.;}
        double ms(int samples)const noexcept{return rate>0?1000.*samples/rate:0.;}
        double deviceMs()const noexcept{return input>0&&output>0?ms(input+output):0.;}
    };
private:
    // One writer, one message-thread reader. The callback never waits for a
    // reader. Reports are coherent even when rate and block size both change.
    static_assert(std::atomic<int>::is_always_lock_free);
    std::array<Report,3> slots{};
    Report latest;
    std::atomic<int> publication{0};
    mutable std::atomic<int> reading{-1};
    std::atomic<bool> resetRequested{false};
    Clock::time_point start{};
    bool measuring=false;
    void publish()noexcept{
        const int active=publication.load(),busy=reading.load();
        int dest=0;
        while(dest==active||dest==busy)++dest;
        slots[dest]=latest;
        publication.store(dest);
    }
public:
    void prepare(double rate)noexcept{
        measuring=false;latest={};
        latest.rate=std::isfinite(rate)&&rate>0?rate:0;
        publish();
    }
    // Called while suspended after prepare(), just before standalone I/O starts.
    void device(int inputSamples,int outputSamples)noexcept{
        latest.input=std::clamp(inputSamples,0,10000000);
        latest.output=std::clamp(outputSamples,0,10000000);
        publish();
    }
    void reset()noexcept{resetRequested.store(true);}
    bool read(Report& out)const noexcept{
        const auto index=publication.load();
        reading.store(index);
        const bool ok=index==publication.load();
        if(ok)out=slots[index];
        reading.store(-1);
        return ok;
    }
    void begin()noexcept{start=Clock::now();measuring=true;}
    void finish(int n,int latency,int quality,int pedals,bool offline)noexcept{
        if(!measuring)return;
        measuring=false;
        record(n,latency,quality,pedals,offline,std::chrono::duration<double,std::milli>(Clock::now()-start).count());
    }
    void record(int n,int latency,int quality,int pedals,bool offline,double elapsedMs)noexcept{
        if(n<=0||latest.rate<=0||!std::isfinite(elapsedMs)||elapsedMs<0)return;
        const bool reset=resetRequested.load(std::memory_order_relaxed)
                        &&resetRequested.exchange(false,std::memory_order_relaxed);
        if(reset||offline!=latest.offline){
            latest.peak=0;latest.over=latest.blocks=0;
        }
        latest.frames=n;latest.latency=latency;latest.quality=quality;latest.pedals=pedals;
        latest.offline=offline;latest.elapsed=elapsedMs;
        const double load=latest.load();
        const double weight=std::min(1.,latest.budget()/300.);
        latest.average=latest.blocks?latest.average+weight*(load-latest.average):load;
        latest.peak=std::max(latest.peak,load);
        ++latest.blocks;
        if(!offline&&load>100.)++latest.over;
        publish();
    }
};
}
