#include "Engine.h"
#include <cstdint>
static rift::Engine amp;
static float samples[4096], second[4096];
extern "C" float* setup(int rate) {amp.prepare(rate);return samples;}
extern "C" void render(int preset,int n) {amp.process(samples,second,n,rift::preset(preset),true);for(int i=0;i<n;++i)samples[i]=.5f*(samples[i]+second[i]);}
