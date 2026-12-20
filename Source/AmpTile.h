#pragma once
#include "GraphGear.h"
namespace rift {
// A single target selects a built-in head, embedded capture or online preview.
struct AmpTile final:juce::TextButton {
    int head=-1;
    juce::Image image;
    juce::String origin;
    CabPalette pal;
    void paintButton(juce::Graphics& g,bool over,bool pressed)override{
        const bool active=getToggleState();
        auto r=getLocalBounds().toFloat();
        auto ink=active?pal.accent:pal.text;
        g.setColour((active?pal.accent.withAlpha(.12f):pal.card).interpolatedWith(ink,pressed?.22f:over?.1f:0.f));
        g.fillRoundedRectangle(r,7);
        g.setColour(active?pal.accent:hasKeyboardFocus(false)?ink:pal.line);
        g.drawRoundedRectangle(r.reduced(1),7,active?2.f:1.f);
        if(head>=0){
            ParallelState state;state.head=head;
            graph::hardware(g,r.reduced(5,6),state,Route::Amplifier);
        }else{
            if(image.isValid())g.drawImage(image,{7,6,40,37},juce::RectanglePlacement::centred);
            else{
                ParallelState state;
                graph::hardware(g,{7,12,42,26},state,Route::Amplifier,0,true);
            }
            g.setColour(active?pal.accent:pal.sub);
            g.setFont(juce::FontOptions(14.f,juce::Font::bold));
            g.drawFittedText(origin,52,6,66,32,juce::Justification::centredLeft,1,.85f);
            g.setColour(ink);g.setFont(juce::FontOptions(16.f,juce::Font::bold));
            g.drawText(getButtonText(),9,46,getWidth()-18,27,juce::Justification::centredLeft,true);
        }
        if(active){
            g.setColour(pal.accent);g.fillEllipse(8,8,7,7);
        }
    }
};
}
