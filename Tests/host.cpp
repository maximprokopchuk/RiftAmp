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
    for(int tab=0;tab<5;tab++){
        view.setTab(tab);
        auto im=view.createComponentSnapshot(view.getLocalBounds());
        juce::File save=juce::File::getCurrentWorkingDirectory().getChildFile("build-out/screen"+juce::String(tab)+".png");
        juce::FileOutputStream stream(save);stream.setPosition(0);stream.truncate();
        CHECK(juce::PNGImageFormat().writeImageToStream(im,stream));
    }
    std::cout<<"Program changes, audio, project restore and all five renders OK\n";
}
