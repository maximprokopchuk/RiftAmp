#include "../Source/Rift.cpp"
#include <iostream>
#define CHECK(v) do{if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    rift::Processor p;
    p.prepareToPlay(48000,512);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> data(2,512);
    for(int i=0;i<rift::numPresets;i++){
        p.setCurrentProgram(i);
        auto state=rift::preset(i);
        for(int k=0;k<rift::count;k++)CHECK(std::abs(state[k]-p.read(k))<.003f);
        p.write(rift::gain,1.45f,true);
        juce::MemoryBlock mem;
        p.getStateInformation(mem);p.applyPreset((i+1)%rift::numPresets,true);
        p.setStateInformation(mem.getData(),int(mem.getSize()));
        CHECK(p.getCurrentProgram()==i&&std::abs(p.read(rift::gain)-1.45f)<.001f);
        data.clear();data.setSample(0,0,.2f);p.processBlock(data,midi);
        CHECK(std::isfinite(data.getMagnitude(0,512)));
    }
    p.setCurrentProgram(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    auto& view=static_cast<rift::Panel&>(*editor);
    auto* button=view.findChildWithID("theme");
    CHECK(button&&button->isVisible()&&p.skin.load()==0);
    juce::AudioBuffer<float> reference(2,512);
    for(int i=0;i<rift::Theme::count;i++){
        view.setSkin(i);
        CHECK(p.skin.load()==i&&button->getTitle().contains(p.palette().name));
        juce::MemoryBlock state;
        p.getStateInformation(state);
        p.setCurrentProgram(1);
        CHECK(p.skin.load()==i);
        p.chooseSkin((i+1)%rift::Theme::count);
        p.setStateInformation(state.getData(),int(state.getSize()));
        CHECK(p.skin.load()==i&&p.getCurrentProgram()==0);
        // The themed editor stays detached from the audio path.
        p.prepareToPlay(48000,512);
        data.clear();data.setSample(0,12,.2f);data.setSample(1,63,-.15f);
        p.processBlock(data,midi);
        if(i==0)reference.makeCopyOf(data);
        for(int ch=0;ch<2;ch++)for(int k=0;k<512;k++)
            CHECK(data.getSample(ch,k)==reference.getSample(ch,k));
        for(int tab=0;tab<5;tab++){
            view.setTab(tab);
            auto im=view.createComponentSnapshot(view.getLocalBounds());
            auto prefix=i==0?juce::String("screen"):juce::String(p.palette().name)+"-";
            juce::File save=juce::File::getCurrentWorkingDirectory().getChildFile("build-out/"+prefix+juce::String(tab)+".png");
            juce::FileOutputStream stream(save);stream.setPosition(0);stream.truncate();
            CHECK(juce::PNGImageFormat().writeImageToStream(im,stream));
        }
    }
    p.chooseSkin(-1);
    CHECK(p.skin.load()==rift::Theme::count-1);
    juce::MemoryBlock dataBlock;
    *p.beat=2;
    p.getStateInformation(dataBlock);
    const int size=int(dataBlock.getSize());
    constexpr int ampBytes=8+4*rift::count;
    constexpr int skinOffset=ampBytes+12;
    CHECK(size>=skinOffset+4);
    for(int n=ampBytes;n<skinOffset+4;n++){
        p.chooseSkin(2);
        p.setStateInformation(dataBlock.getData(),n);
        CHECK(p.skin.load()==0);
        CHECK(p.beat->getIndex()==(n>=skinOffset?2:0));
    }
    p.chooseSkin(2);
    std::memset(static_cast<char*>(dataBlock.getData())+skinOffset,0xff,4);
    p.setStateInformation(dataBlock.getData(),size);
    CHECK(p.skin.load()==0);
    view.setSkin(0);
    view.setSize(720,525);
    CHECK(button->getWidth()>=28 && button->getHeight()>=23);
    std::cout<<"Program changes, audio, project restore and all 20 theme renders OK\n";
}
