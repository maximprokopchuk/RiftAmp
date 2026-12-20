#include "../Source/MasterEqView.h"
#include <iostream>

#define CHECK(q) do{if(!(q)){std::cerr<<"Failed at "<<__LINE__<<" "<<#q<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    rift::uiChoice().store(false);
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
    bool chain=false;
    int graphic=0;
    view.fromChain=[&]{return chain;};
    view.showGraphic=[&]{++graphic;};
    int edits=0;view.changed=[&]{++edits;};
    auto click=[&](juce::String name){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(name));
        if(!b||!b->isVisible()||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto caption=[&](juce::String name){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(name));
        return b?b->getButtonText():juce::String{};
    };
    auto dial=[&](int i,double value){
        auto* k=dynamic_cast<juce::Slider*>(view.findChildWithID("knob"+juce::String(i)));
        if(!k)return false;
        k->setValue(value,juce::sendNotificationSync);return true;
    };
    int renders=0;
    auto save=[&](juce::String key){
        for(int i=0;i<view.getNumChildComponents();++i){
            auto* a=view.getChildComponent(i);
            if(!a->isVisible())continue;
            if(!view.getLocalBounds().contains(a->getBounds())||a->getHeight()<24)return false;
            for(int j=0;j<i;++j){
                auto* b=view.getChildComponent(j);
                if(b->isVisible()&&b->getBounds().intersects(a->getBounds()))return false;
            }
        }
        ++renders;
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
    constexpr int sizes[][2]={{720,480},{720,559},{990,768},{1536,1192}};
    for(const auto& [width,height]:sizes){
        const auto key=height==480?juce::String("720x480"):juce::String(width);
        const float scale=width/990.f;
        const float plotHeight=height==480?152.f:260.f;
        const float centreY=height*.5f-114*scale;
        auto drag=[&](float f0,float db0,float f1,float db1){
            auto pos=[&](float hz,float db){
                return juce::Point<float>{(65+857*std::log10(hz/20.f)/3)*scale,centreY-plotHeight*db*scale/36};
            };
            auto p=pos(f0,db0);auto t=juce::Time::getCurrentTime();
            auto e=juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),p,
                juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,t,p,t,1,false);
            auto end=e.withNewPosition(pos(f1,db1));
            view.mouseDown(e);view.mouseDrag(end);view.mouseUp(end);
        };
        eq.prepare(48000);CHECK(eq.set(state));
        view.setSize(width,height);view.open();
        CHECK(caption("Graphic").startsWith("A ")&&caption("Close")=="Done");
        CHECK(click("Equalizer")&&click("Band 3"));
        auto x=dry;eq.process(x.data(),nullptr,int(x.size()),true);view.refresh();
        CHECK(save(key));
        CHECK(click("Language")&&save("ru-dynamic-"+key)&&click("Language"));
        CHECK(click("Multiband")&&click("Band 2"));
        CHECK(save("multiband-"+key));
        CHECK(click("Language")&&save("ru-multiband-"+key)&&click("Language"));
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
        // Bypass remembers the signed range separately for each band.
        CHECK(dial(4,4.5)&&click("Dynamic")&&eq.snapshot().bands[2].range==0);
        CHECK(click("Undo")&&eq.snapshot().bands[2].range==4.5f);
        CHECK(click("Redo")&&eq.snapshot().bands[2].range==0);
        CHECK(click("Band 1")&&dial(4,-8.5)&&click("Dynamic")&&eq.snapshot().bands[0].range==0);
        CHECK(click("Clear")&&click("Undo"));
        CHECK(click("Dynamic")&&eq.snapshot().bands[0].range==-8.5f);
        CHECK(click("Band 3")&&click("Dynamic")&&eq.snapshot().bands[2].range==4.5f);
        CHECK(dial(4,0)&&eq.snapshot().bands[2].range==0&&click("Undo"));
        CHECK(click("Dynamic")&&click("Reset band")&&click("Dynamic")&&eq.snapshot().bands[2].range==-6.f);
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
        CHECK(save("draw-"+key));
        CHECK(click("Language")&&save("ru-"+key)&&click("Language"));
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
        CHECK(click("Clear")&&save("empty-"+key));
        CHECK(view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))&&!view.isVisible());
        // A legacy dynamic-only node used to disappear as soon as the range hit zero.
        auto legacy=state;legacy.bands[2].gain=0;legacy.bands[2].range=-3.5f;
        CHECK(eq.set(legacy));
        chain=true;view.open();
        CHECK(caption("Close").contains("Chain")&&click("Band 3")&&click("Dynamic"));
        CHECK(eq.snapshot().visible(2)&&eq.snapshot().bands[2].range==0);
        CHECK(click("Language")&&caption("Graphic").startsWith("A "));
        CHECK(caption("Undo")==juce::String::fromUTF8("Отменить")&&caption("Close")==juce::String::fromUTF8("К цепи"));
        CHECK(save("ru-chain-"+key));
        CHECK(click("Close")&&!view.isVisible());
        chain=false;view.open();
        CHECK(click("Dynamic")&&eq.snapshot().bands[2].range==-3.5f);
        CHECK(click("Dynamic"));
        // A patch change must release both the previous range and its undo history.
        auto next=state;next.bands[2].range=0;
        CHECK(eq.set(next));view.refresh();
        CHECK(!click("Undo")&&click("Band 3")&&click("Dynamic")&&eq.snapshot().bands[2].range==-6.f);
        const auto before=graphic;
        CHECK(click("Graphic")&&!view.isVisible()&&graphic==before+1);
    }
    // Both the global header and the editor can change language while docked.
    view.languageChanged=[](bool russian){rift::uiChoice().store(russian);};
    view.open();
    rift::uiChoice().store(true);view.refresh();
    CHECK(caption("Close")==juce::String::fromUTF8("Готово"));
    CHECK(click("Language")&&!rift::uiRussian()&&caption("Close")=="Done");
    CHECK(click("Close"));
    CHECK(edits>=36);
    std::cout<<"Master EQ navigation, gestures, dynamic range, history, session data and "<<renders<<" renders passed\n";
}
