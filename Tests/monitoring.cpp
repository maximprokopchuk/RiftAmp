#include "../Source/Monitoring.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>

int main(){
    using namespace rift::monitoring;
    const std::vector<int> sizes{512,16,128,64,256,32,0,-1};
    assert(initialBuffer==128);
    assert(quickBuffer(sizes,44100,512)==64);
    assert(quickBuffer(sizes,48000,128)==64);
    assert(quickBuffer(sizes,96000,256)==128);
    assert(quickBuffer(sizes,192000,512)==256);
    assert(quickBuffer(sizes,48000,64)==0);
    assert(quickBuffer(sizes,48000,32)==0);
    assert(quickBuffer(sizes,0,512)==0);
    assert(quickBuffer(sizes,48000,0)==0);
    assert(quickBuffer(std::vector<int>{},48000,512)==0);
    assert(quickBuffer(std::vector<int>{512,144,96},48000,512)==96);
    assert(quickBuffer(std::vector<int>{512,1024},48000,512)==0);
    assert(deviceMilliseconds(48000,96,144)==5.);
    assert(deviceMilliseconds(44100,220,221)==10.);
    assert(deviceMilliseconds(48000,0,144)==0);
    assert(deviceMilliseconds(48000,96,-1)==0);
    assert(deviceMilliseconds(0,96,144)==0);
    assert(deviceMilliseconds(std::numeric_limits<double>::quiet_NaN(),96,144)==0);
    puts("Monitoring buffer selection and device I/O estimates OK");
}
