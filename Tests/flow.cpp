#define RIFT_TEMP_PREFERENCES 1
#include "../Source/Rift.cpp"
#include "../Source/FlowCanvas.h"
#include "../Source/FlowPicker.h"
#include "../Source/FlowInspector.h"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Flow failure at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    using N=FlowNode;
    Flow f;f.active=true;
    CHECK(f.valid()&&f.split(0,0)&&f.split(1,1)&&f.split(f.count,f.count));
    CHECK(f.count==9&&f.valid());
    CHECK(!f.canMove(0,3)&&!f.canMove(3,8)&&!f.canMove(4,0));
    CHECK(f.addBlock(2,Route::Amplifier,-1)&&f.addBlock(4,Route::Amplifier,-1));
    CHECK(f.addBlock(5,Route::Amplifier,-1)&&f.addBlock(f.count-1,Route::Amplifier,-1));
    CHECK(f.valid()&&!f.duplicate(2));
    FlowTiming t(f,{7,9,13,11});
    CHECK(t.pad[1]==15&&t.pad[0]==-22&&t.pad[2]==11&&t.total==33);
    auto malformed=f;malformed.nodes[0].slot=1;
    CHECK(!malformed.valid());
    CHECK(f.join(1)&&f.join(0)&&f.join(2)&&f.valid()&&f.count==4);
    Flow nested;nested.active=true;
    for(int i=0;i<Flow::maxDepth;i++)CHECK(nested.split(i,i));
    CHECK(!nested.split(Flow::maxDepth,Flow::maxDepth));
    for(int i=Flow::maxDepth;i<Flow::maxSplits;i++)CHECK(nested.split(0,0));
    CHECK(!nested.split(0,0));
    auto owner=std::make_unique<Processor>();
    auto& p=*owner;
    p.prepareToPlay(48000,64);
    auto original=p.flowSnapshot();
    CHECK(original.valid()&&!p.matrix.active());
    auto render=[](Processor& proc,int length=193,int channels=2){
        AudioBuffer<float> data(channels,length);
        for(int i=0;i<length;++i)for(int c=0;c<channels;++c)data.setSample(c,i,.15f*std::sin(.07f*i));
        proc.processGuitar(data);return data;
    };
    auto peak=[&](Processor& proc){auto data=render(proc);return data.getMagnitude(0,data.getNumSamples());};
    auto start=original;
    start.count=0;CHECK(start.split(0,0)&&start.split(1,1)&&start.split(6,6));
    start.mixers[0].invertB=true;
    CHECK(p.applyFlow(start));
    CHECK(peak(p)<.00001f); // polarity null through nested and serial dry branches
    start.mixers[0].solo=2;CHECK(p.applyFlow(start));
    for(int i=0;i<15;i++)render(p);
    CHECK(peak(p)>.01f);
    start.mixers[0].solo=0;start.mixers[0].invertB=false;
    start.mixers[2].solo=1;start.mixers[2].panA=100;
    CHECK(p.applyFlow(start));
    for(int i=0;i<17;i++)render(p);
    auto pan=render(p);
    CHECK(pan.getMagnitude(0,0,193)<.0001f&&pan.getMagnitude(1,0,193)>.01f);
    CHECK(render(p,64,1).getMagnitude(0,64)>.01f);
    for(int i=0;i<Pedal::types;i++){
        auto chain=original;
        CHECK(chain.addPedal(3,Pedal::make(Pedal::Type(i)))&&chain.duplicate(3));
        CHECK(chain.nodes[3].slot!=chain.nodes[4].slot&&chain.split(3,4));
        CHECK(chain.move(7,5)==5&&chain.valid()&&p.applyFlow(chain));
        auto data=render(p,511);
        for(int j=0;j<511;j++)CHECK(std::isfinite(data.getSample(0,j)));
    }
    auto amp=original;
    int pos=amp.find(N::Native,0,Route::Amplifier);
    CHECK(pos>=0&&amp.split(pos,pos+1)&&amp.addBlock(pos+3,Route::Amplifier,int(Head::Forge)));
    CHECK(amp.addBlock(pos+4,Route::Cabinet,1)&&amp.addPedal(pos+5,Pedal::starter(Pedal::Tape)));
    CHECK(amp.split(pos+3,pos+4)&&amp.split(amp.count,amp.count));
    CHECK(p.applyFlow(amp)&&peak(p)>0);
    auto patch=p.patch("Split");
    CHECK(p.saveScene(0,"One")&&p.saveScene(1,"Two")&&p.saveScene(2,"Three")&&p.saveScene(3,"Four"));
    CHECK(JSON::toString(p.patch("Set")).getNumBytesAsUTF8()<65536);
    p.applyPreset(0,false);CHECK(!p.matrix.active()&&p.recallScene(1)&&p.matrix.active());
    CHECK(p.recall(patch)&&p.matrix.snapshot().count==amp.count);
    patch.getDynamicObject()->setProperty("chain","100.bad");
    CHECK(!p.recall(patch)&&p.matrix.snapshot().count==amp.count);
    MemoryOutputStream encoded;flowCodec::write(encoded,amp);
    for(int len=0;len<int(encoded.getDataSize());++len){
        MemoryInputStream input(encoded.getData(),len,false);Flow bad;
        CHECK(!flowCodec::read(input,bad));
    }
    const char* model=R"({"version":"0.5.4","architecture":"Linear","sample_rate":44100,"config":{"receptive_field":1,"bias":false},"weights":[0.5]})";
    RigSetup setup;setup.nam=true;setup.files[2].bytes.append(model,std::strlen(model));
    CHECK(p.source(1).configure(setup));
    amp.nodes[amp.find(N::Native,1,Route::Amplifier)].external=true;
    CHECK(p.applyFlow(amp)&&p.getLatencySamples()==p.source(1).latency.load()&&p.getLatencySamples()>0);
    MemoryBlock state;p.getStateInformation(state);
    auto clone=std::make_unique<Processor>();
    clone->setStateInformation(state.getData(),int(state.getSize()));
    CHECK(clone->matrix.active()&&clone->matrix.snapshot().count==amp.count&&clone->source(1).setup().nam);
    for(double rate:{44100.,48000.,96000.}){
        p.prepareToPlay(rate,128);clone->prepareToPlay(rate,128);
        CHECK(clone->getLatencySamples()==p.getLatencySamples());
        for(int n:{1,8,63,64,65,1129}){
            auto a=render(p,n),b=render(*clone,n);
            for(int i=0;i<n;i++)CHECK(std::abs(a.getSample(0,i)-b.getSample(0,i))<.00001f);
        }
    }
    CHECK(peak(p)>.00001f);
    std::cout<<"Nested, repeated and dry branches, polarity null, solo, pan, 29 movable effects, session NAM latency and recall OK\n";
}
