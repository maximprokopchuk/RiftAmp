#include "../Source/MasterEqView.h"
#include <iostream>

#define CHECK(q) do{if(!(q)){std::cerr<<"Failed at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    rift::MasterEq eq;
    auto state=eq.snapshot();state.enabled=true;
    const float db[]={-4,2,-5,2,-2,3};
    for(int i=0;i<6;++i)state.bands[i].gain=db[i];
    state.bands[2].range=-6;state.bands[2].threshold=-43;state.compressor=true;
    for(auto& l:state.lanes)l.threshold=-38;
    CHECK(eq.set(state));
    juce::MemoryBlock bytes;
    juce::MemoryOutputStream out(bytes,false);eq.write(out);out.flush();
    CHECK(bytes.getSize()==rift::MasterEq::bytes);
    juce::MemoryInputStream in(bytes,false);
    rift::MasterEqState decoded;CHECK(rift::MasterEq::readPatch(&in,decoded)&&in.isExhausted());
    CHECK(decoded.compressor&&decoded.enabled&&decoded.bands[2].range==-6);
    rift::MasterEqView view(eq);
    view.showGraphic=[]{};
    int edits=0;view.changed=[&]{++edits;};
    auto click=[&](juce::String name){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(name));
        if(!b||!b->isVisible()||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto dial=[&](int i,double value){
        auto* k=dynamic_cast<juce::Slider*>(view.findChildWithID("knob"+juce::String(i)));
        if(!k)return false;
        k->setValue(value,juce::sendNotificationSync);return true;
    };
    auto save=[&](juce::String key){
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/master-eq-"+key+".png"));
        stream.setPosition(0);stream.truncate();
        return juce::PNGImageFormat().writeImageToStream(image,stream);
    };
    // A repeatable synthetic power chord, with noise to fill the spectrum.
    std::vector<float> dry(48000);
    juce::Random random(62);
    float hiss=0;
    for(int i=0;i<48000;++i){
        const float t=2*rift::pi*i/48000;
        hiss+=.42f*(random.nextFloat()-.5f-hiss);
        float chord=.40f*std::sin(82.41f*t)+.21f*std::sin(123.47f*t)+.17f*std::sin(165.2f*t);
        dry[i]=.21f*std::tanh(7*chord)+.24f*hiss;
    }
    for(int width:{720,990,1536}){
        int height=width==720?559:width==990?768:1192;
        float scale=std::min(width/990.f,height/768.f);
        auto point=[&](float x,float y){return juce::Point<float>{width*.5f+(x-495)*scale,height*.5f+(y-384)*scale};};
        auto drag=[&](float f0,float db0,float f1,float db1){
            auto pos=[&](float hz,float db){return point(65+857*std::log10(hz/20.f)/3,270-260*db/36);};
            auto p=pos(f0,db0);auto t=juce::Time::getCurrentTime();
            auto e=juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),p,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,p,t,1,false);
            auto end=e.withNewPosition(pos(f1,db1));
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        eq.prepare(48000);CHECK(eq.set(state));
        view.setSize(width,height);view.open();
        CHECK(click("Equalizer")&&click("Band 3"));
        auto x=dry;eq.process(x.data(),nullptr,int(x.size()),true);view.refresh();
        CHECK(save(juce::String(width)));
        CHECK(click("Multiband")&&click("Band 2"));
        CHECK(save("multiband-"+juce::String(width)));
        drag(160,0,250,0);drag(2400,0,3600,0);
        auto edited=eq.snapshot();CHECK(edited.low==250&&edited.high==3600);
        CHECK(click("Band 3")&&dial(3,5)&&eq.snapshot().lanes[2].ratio==5);
        CHECK(click("Dynamic")&&!eq.snapshot().compressor);
        CHECK(click("Reset band")&&eq.snapshot().lanes[2].ratio==2);
        CHECK(click("Equalizer")&&click("Band 3"));
        drag(420,-5,950,7);edited=eq.snapshot();
        CHECK(edited.bands[2].frequency==950&&edited.bands[2].gain==7);
        CHECK(click("Shape")&&eq.snapshot().bands[2].shape==rift::MasterEqState::LowShelf);
        CHECK(click("Active")&&!eq.snapshot().bands[2].active);
        CHECK(click("Dynamic")&&eq.snapshot().bands[2].range==0);
        CHECK(dial(2,3.5)&&eq.snapshot().bands[2].q==3.5f);
        CHECK(click("Power")&&!eq.snapshot().enabled);
        CHECK(click("Freeze"));CHECK(click("Analyzer"));CHECK(!click("Freeze"));CHECK(click("Analyzer"));
        CHECK(click("Reset")&&!eq.snapshot().enabled);
        CHECK(eq.set(state));view.refresh();
        CHECK(click("Power")&&!eq.snapshot().enabled);
        // Add eight points away from the original slots, then draw two
        // contours in opposite directions and adjust one without its neighbour.
        CHECK(click("Reset")&&click("Power")&&click("Equalizer")&&click("Points"));
        for(int i=0;i<8;i++){
            const float hz=40*std::pow(2.f,float(i));
            drag(hz,0,hz,i%2?3.f:-3.f);
            CHECK(eq.snapshot().placed[i]&&eq.snapshot().bands[i].frequency==hz);
        }
        CHECK(click("Clear")&&click("Undo")&&eq.snapshot().placed[7]);
        CHECK(click("Redo")&&!eq.snapshot().placed[7]);
        CHECK(click("Example")&&eq.snapshot().curves[0].size==7);
        CHECK(click("Curve 1"));
        auto audio=dry;eq.process(audio.data(),nullptr,int(audio.size()),true);view.refresh();
        CHECK(save("draw-"+juce::String(width)));
        CHECK(click("Language")&&save("ru-"+juce::String(width))&&click("Language"));
        CHECK(click("Clear")&&click("Draw"));
        drag(80,4,700,-5);drag(9000,-5,300,6);
        CHECK(eq.snapshot().curves[0].size>=2&&eq.snapshot().curves[1].size>=2);
        CHECK(click("Points")&&click("Curve 1"));
        drag(80,4,115,8);CHECK(eq.snapshot().curves[0].points[0].db==8&&eq.snapshot().curves[1].points[0].db==6);
        CHECK(dial(0,70)&&std::abs(eq.snapshot().curves[0].amount-.7f)<1.e-5);
        CHECK(click("Active")&&!eq.snapshot().curves[0].active);
        CHECK(click("Delete")&&!eq.snapshot().curves[0].size&&eq.snapshot().curves[1].size);
        CHECK(click("Undo")&&eq.snapshot().curves[0].size);
        CHECK(click("Dynamic EQ"));drag(145,0,165,-1);
        CHECK(eq.snapshot().bands[0].range==-6.f);
        CHECK(click("Clear")&&save("empty-"+juce::String(width)));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
        view.open();CHECK(click("Close")&&!view.isVisible());
    }
    CHECK(edits>=36);
    std::cout<<"Master EQ gestures, sliders, analyzer, session data and 15 renders passed\n";
}
