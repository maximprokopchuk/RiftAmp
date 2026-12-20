#include "../Source/Rift.cpp"
#include "../Source/DiagnosticsView.h"
#include <chrono>
#include <iostream>

using namespace rift;
#define CHECK(q) do{if(!(q)){std::cerr<<"Check failed at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    ScopedJuceInitialiser_GUI gui;
    auto owner=std::make_unique<Processor>();auto& p=*owner;
    using Clock=std::chrono::steady_clock;
    MidiBuffer midi;
    std::uint64_t hash=14695981039346656037ull;
    for(int presetIndex=0;presetIndex<factory::size;++presetIndex){
        p.applyPreset(presetIndex,false);
        p.prepareToPlay(48000,64);
        AudioBuffer<float> block(2,64);
        for(int b=0;b<32;++b){
            for(int i=0;i<64;++i){
                block.setSample(0,i,.09f*std::sin(.1f*(b*64+i)));
                block.setSample(1,i,.11f*std::sin(.14f*(b*64+i)));
            }
            p.processBlock(block,midi);
            for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i){
                const float x=block.getSample(ch,i);CHECK(std::isfinite(x));
                std::uint32_t bits;
                std::memcpy(&bits,&x,4);
                hash=(hash^bits)*1099511628211ull;
            }
        }
    }
    std::cout<<"Static preset fingerprint "<<std::hex<<hash<<std::dec<<std::endl;
    p.applyPreset(0,false);
    for(int size:{32,64,128}){
        p.prepareToPlay(48000,size);
        AudioBuffer<float> block(2,size);
        auto start=Clock::now();
        for(int b=0;b<96000/size;++b){
            for(int i=0;i<size;++i){
                block.setSample(0,i,.09f*std::sin(.1f*(b*size+i)));
                block.setSample(1,i,.11f*std::sin(.14f*(b*size+i)));
            }
            p.processBlock(block,midi);
        }
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        std::cout<<"Stereo, "<<size<<" frames, "<<ms/2<<" ms/s"<<std::endl;
    }

    // Compare each first guitar sample after a switch with its predecessor.
    // The bridge must hand back the incoming signal after exactly 3 ms.
    for(int sr:{44100,48000,96000}){
        p.applyPreset(7,false);p.prepareToPlay(sr,64); // Forge 51 supports channel changes.
        AudioBuffer<float> block(2,64);
        float previous[2]{};
        int pos=0;
        auto play=[&](bool switched){
            for(int i=0;i<64;++i,++pos)for(int ch=0;ch<2;++ch)
                block.setSample(ch,i,.09f*std::sin((ch?.047f:.051f)*pos));
            p.processBlock(block,midi);
            bool ok=true;
            for(int ch=0;ch<2;++ch){
                if(switched&&block.getSample(ch,0)!=previous[ch])ok=false;
                previous[ch]=block.getSample(ch,63);
                if(!std::isfinite(previous[ch]))ok=false;
            }
            return ok;
        };
        for(int i=0;i<40;++i)CHECK(play(false));
        auto user=p.patch("Test");
        p.applyPreset(3,true);CHECK(play(true));
        p.setCurrentProgram(5);CHECK(play(true));
        CHECK(p.recall(user));CHECK(play(true));
        PedalBoard board;board.add(Pedal::Razor,true);CHECK(p.pedals.set(board));
        CHECK(play(true));
        board.slots[0].enabled=false;CHECK(p.pedals.set(board));CHECK(play(true));
        CHECK(p.pedals.set({}));CHECK(play(true));
        p.write(channel,1,true);CHECK(play(true));
        for(int i=0;i<10;++i)CHECK(play(false));
        Diagnostics::Report report;
        CHECK(p.diagnostics.read(report)&&report.blocks==57&&report.rate==sr&&report.frames==64);
        CHECK(report.average>0&&report.peak>=report.average&&report.latency==0);
    }
    p.applyPreset(0,false);
    p.prepareToPlay(48000,128);
    DiagnosticsView view(p);
    view.setSize(990,768);view.open();
    AudioBuffer<float> block(2,128);
    auto snapshot=[&](String name){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile("build-out/diagnostics-"+name+".png"));
        stream.setPosition(0);stream.truncate();
        return PNGImageFormat().writeImageToStream(image,stream);
    };
    CHECK(snapshot("idle"));
    int pos=0;
    for(int frame=0;frame<120;++frame){
        if(frame==42)*p.liveQuality=2;
        if(frame==84)*p.liveQuality=1;
        if(frame==42){
            PedalBoard b;
            for(auto fx:{Pedal::Razor,Pedal::Gate,Pedal::Harmony,Pedal::Hall})b.add(fx,fx>=Pedal::Harmony);
            CHECK(p.pedals.set(b));
        }
        for(int j=0;j<37;++j){
            for(int i=0;i<128;++i,++pos){
                block.setSample(0,i,.09f*std::sin(.1f*pos));
                block.setSample(1,i,.11f*std::sin(.14f*pos));
            }
            p.processBlock(block,midi);
        }
        view.refresh();
    }
    for(int width:{720,990,1536}){
        view.setSize(width,roundToInt(width*1192./1536.));
        view.applyTheme(Theme::get(width==1536?1:0));
        CHECK(snapshot(String(width)));
    }
    auto* button=dynamic_cast<TextButton*>(view.findChildWithID("Reset stats"));
    CHECK(button);button->onClick();p.processBlock(block,midi);
    Diagnostics::Report report;
    CHECK(p.diagnostics.read(report)&&report.blocks==1);
    CHECK(view.keyPressed(KeyPress(KeyPress::escapeKey))&&!view.isVisible());
    std::cout<<"Preset transitions, pedal switches, reports and screenshots passed"<<std::endl;
}
