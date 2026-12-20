#pragma once
#include "GraphGear.h"
#include "PedalGuide.h"

namespace rift::graph {
// All cards resolve back to PedalGuide, including the fixed blocks. The
// order of the UI is independent of route indices and saved board IDs.
class EffectCard final:public juce::TextButton {
    void pedal(Graphics& g,Box b,const pedalGuide::Entry& e)const{
        if(e.chain()){
            hardware(g,b,ParallelState{},e.block);
            return;
        }
        const auto color=Colour(0xff000000u|pedalGuide::model(e).colour);
        auto body=centre(b.getCentre(),b.getHeight()*.64f,b.getHeight()-3);
        plate(g,body.translated(0,2),palette.dark,palette.dark,4);
        plate(g,body,color.darker(.25f),color,4);
        for(int i=0;i<3;i++){
            auto p=body.getRelativePoint(.21f+i*.29f,.22f);
            g.setColour(palette.dark);g.fillEllipse(centre(p,7,7));
            g.setColour(palette.ink);g.drawLine(p.x,p.y,p.x+i-1,p.y-2.5f,1);
        }
        g.setColour(palette.dark.withAlpha(.7f));
        for(int i=0;i<5;i++){
            float x=body.getCentreX()+(i-2)*3.f;
            const float h=2+2*((e.type+3*i)%5);
            g.drawLine(x,body.getCentreY()-h*.5f,x,body.getCentreY()+h*.5f,1.5f);
        }
        g.setColour(palette.dark);g.fillEllipse(centre(body.getRelativePoint(.5f,.8f),8,8));
        g.setColour(palette.ink);g.fillEllipse(centre(body.getRelativePoint(.5f,.8f),6,6));
    }
public:
    Palette palette;
    int index=0,lane=0;
    bool family=true;
    String detail;
    void paintButton(Graphics& g,bool over,bool down)override{
        const float scale=getHeight()/84.f;
        if(scale<=0)return;
        g.addTransform(juce::AffineTransform::scale(scale));
        auto b=(getLocalBounds().toFloat()/scale).reduced(1);
        const auto& e=pedalGuide::entries[index];
        const auto highlight=palette.signal[lane];
        const bool active=getToggleState();
        auto fill=active?palette.panel.interpolatedWith(highlight,.13f):palette.raised;
        if(over||down)fill=fill.interpolatedWith(highlight,down?.32f:.12f);
        plate(g,b,fill,hasKeyboardFocus(false)?palette.ink:active||over?highlight:palette.edge,8,1.3f);
        if(family){
            pedal(g,b.withTrimmedBottom(24).reduced(2,4),e);
            label(g,b.withTrimmedLeft(b.getWidth()-21).withHeight(23),detail,15,highlight);
            label(g,b.removeFromBottom(26).reduced(2,0),getButtonText(),16,palette.ink);
        }else{
            pedal(g,b.removeFromLeft(43).reduced(2,12),e);
            b.removeFromRight(4);
            label(g,b.withHeight(40).translated(0,7),getButtonText(),18,palette.ink,Justify::centredLeft);
            label(g,b.withTrimmedTop(39).withHeight(28),detail,15,
                  e.chain()?highlight:palette.muted,Justify::centredLeft);
        }
    }
};

// A shared section is a real stop on the route. Show its contents without
// requiring the user to enter the board, including bypassed pedals.
class PedalSection final:public juce::TextButton {
    String detail;
public:
    Palette palette;
    void update(const PedalBoard& board,bool after,bool split){
        int from=after?board.split:0,to=after?board.count:board.split;
        const auto heading=after?(split?uiText("After mixer","После микшера"):uiText("After path","После цепи")):
                                 (split?uiText("Before both paths","До обеих веток"):uiText("Before path","До цепи"));
        auto name=[&](int i){
            const auto& p=board.slots[i];
            return p.enabled?String(p.model().name):"("+String(p.model().name)+")";
        };
        detail=after?uiText("+ Output pedal","+ Педаль на выход"):uiText("+ Input pedal","+ Педаль на вход");
        String tip=heading;
        if(to>from){
            detail=name(from);
            if(to==from+2)detail+=String::fromUTF8(" → ")+name(from+1);
            if(to>from+2)detail+="   +"+String(to-from-1);
            for(int i=from;i<to;i++)tip+=String::fromUTF8(" → ")+name(i);
        }
        setButtonText(heading);setTitle(heading+"  "+detail);setTooltip(tip);repaint();
    }
    void paintButton(Graphics& g,bool over,bool down)override{
        const float scale=getHeight()/48.f;
        if(scale<=0)return;
        g.addTransform(juce::AffineTransform::scale(scale));
        auto b=(getLocalBounds().toFloat()/scale).reduced(1);
        const auto highlight=palette.signal[0];
        plate(g,b,over||down?palette.raised.interpolatedWith(highlight,down?.26f:.13f):palette.panel,
            hasKeyboardFocus(false)?palette.ink:over?highlight:palette.edge,7);
        b.reduce(8,0);
        label(g,b.removeFromTop(22),getButtonText(),15,palette.muted);
        label(g,b.translated(0,-2),detail,17,highlight);
    }
};
}
