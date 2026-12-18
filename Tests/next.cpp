#include "../Source/Rift.cpp"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Integration failure at "<<__LINE__<<": "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto first=std::make_unique<Processor>();
    auto& p=*first;
    p.applyPreset(23,true);
    *p.pedalExpression=33;
    p.toneBookmark=(47001<<2)|1;
    auto route=p.route();route.advanced=true;
    route.move(4,8);p.changeRoute(route);
    p.powerStage.values[PowerParameters::Sag]->setValueNotifyingHost(.72f);
    ParallelState lane;
    lane.on=true;lane.head=2;lane.panA=-73;lane.panB=43;
    CHECK(p.parallel.configure(lane));
    PedalBoard board;
    CHECK(board.add(Pedal::Razor,false)&&board.add(Pedal::Tape,true)&&p.pedals.set(board));
    auto phrase=p.drums.phrase(0);
    phrase.apply(DrumPhrase::Breakdown,1);
    p.drums.change(0,phrase);p.drums.setMixer(DrumMix::live());
    *p.drumPlay=true;
    MemoryBlock state;p.getStateInformation(state);
    auto second=std::make_unique<Processor>();
    auto& q=*second;
    q.setStateInformation(state.getData(),int(state.getSize()));
    auto sound=[&]{
        auto b=q.pedals.board();
        auto s=q.parallel.settings();
        return b.count==2&&b.split==1&&b.slots[0].type==Pedal::Razor&&b.slots[1].type==Pedal::Tape&&
               q.route().pack()==route.pack()&&s.on&&s.head==2&&s.panA==-73&&s.panB==43&&
               std::abs(q.powerStage.read(PowerParameters::Sag)-7.2f)<.01f&&q.pedalExpression->get()==33;
    };
    CHECK(sound()&&q.toneBookmark.load()==p.toneBookmark.load()&&q.getCurrentProgram()==23);
    CHECK(!q.drumPlay->get()&&q.drums.phrase(0)==phrase&&q.drums.mixer().pack()==DrumMix::live().pack());
    MemoryBlock out;q.getStateInformation(out);CHECK(out==state);
    q.compare();q.pedals.set({});q.parallel.configure({});q.setCurrentProgram(3);
    q.compare();CHECK(sound());q.compare();CHECK(!q.parallel.enabled()&&q.pedals.board().count==0);
    auto patch=JSON::parse(JSON::toString(p.patch("Tight stereo")));
    q.toneBookmark=0;q.drums.change(0,Drums::factory(0));
    CHECK(q.recall(patch)&&sound()&&q.toneBookmark==0&&!q.drums.edited(0));
    patch.getDynamicObject()->setProperty("rack","2147483647.invalid");
    CHECK(!q.recall(patch)&&sound());
    // Replay the exact bytes that would have existed before the new trailer.
    int end=0;
    for(int i=0;i<int(state.getSize())-12;i++)
        if(ByteOrder::littleEndianInt(static_cast<const char*>(state.getData())+i)==0x54334b31){end=i;break;}
    CHECK(end>0);
    q.setStateInformation(state.getData(),end);
    CHECK(!q.parallel.enabled()&&!q.pedals.board().count&&!q.drums.edited(0)&&q.toneBookmark==0);
    CHECK(q.pedalExpression->get()==100&&q.powerStage.read(PowerParameters::Sag)==5&&q.ampModel->getIndex()==2);
    q.setStateInformation(state.getData(),int(state.getSize()));
    *p.drumPlay=false;
    for(int rate:{44100,48000,96000}){
        p.prepareToPlay(rate,128);q.prepareToPlay(rate,128);
        AudioBuffer<float> a(2,128),b(2,128);MidiBuffer midi;
        for(int i=0;i<32;++i){
            for(int j=0;j<128;++j)for(int ch=0;ch<2;ch++)a.setSample(ch,j,.15f*std::sin((i*128+j)*.024));
            b.makeCopyOf(a);p.processBlock(a,midi);q.processGuitar(b);q.mixDrums(b);
            for(int ch=0;ch<2;++ch)for(int j=0;j<128;++j)CHECK(a.getSample(ch,j)==b.getSample(ch,j));
        }
    }
    std::cout<<"Extended project, portable patches, A/B, legacy defaults and three-rate audio recall passed\n";
}
