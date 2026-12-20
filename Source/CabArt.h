#pragma once
#include "UiLanguage.h"
#include "Power.h"
#include "Parameters.h"
#include "Theme.h"

extern "C" const unsigned char riftCabsBegin[],riftCabsEnd[];

namespace rift {
// The six fronts share the same 3 by 2 atlas in the browser and the editor.
// JUCE caches the decoded image across simultaneous plug-in instances.
struct CabArt {
    static juce::Image image(int index){
        auto atlas=juce::ImageCache::getFromMemory(riftCabsBegin,int(riftCabsEnd-riftCabsBegin));
        auto w=atlas.getWidth()/3,h=atlas.getHeight()/2;
        return atlas.getClippedImage({index%3*w,index/3*h,w,h});
    }
    static juce::String name(int index){
        return index<3?cabs[index]:PowerSettings::voices[index-2];
    }
    static juce::String tab(int index){
        return index==0?uiText("Model","Модель"):index==1?uiText("Dual","Пара"):uiText("Room","Комната");
    }
    static juce::String slotName(int id,const juce::String& wav){
        return id==3?"IR  /  "+wav:name(id<3?id:id-1);
    }
    static juce::String closeLabel(bool chain){
        return chain?uiText("< Chain","К цепи"):uiText("Close","Закрыть");
    }
    static juce::String powerLabel(bool on){
        return on?uiText("Cab on","Каб. вкл."):uiText("Cab off","Каб. выкл.");
    }
    template<class P> static bool laneMuted(const P& proc){
        if(!proc.route().advanced)return false;
        const auto side=proc.parallel.settings();
        return side.on&&(side.solo==2||(!side.solo&&side.blend>=100));
    }
    // Centres of the lower cones and radius as fractions of the full tile.
    struct Geometry {float left,right,y,radius;};
    static constexpr Geometry cones[]={
        {.33f,.71f,.64f,.15f},{.31f,.69f,.65f,.16f},{.29f,.68f,.58f,.16f},
        {.33f,.71f,.64f,.14f},{.30f,.68f,.60f,.15f},{.28f,.69f,.55f,.17f}
    };
};

struct CabPalette {
    juce::Colour accent,text,sub,line,panel,inset,card;
    static CabPalette from(const Theme& theme){
        return {theme.accent,theme.text,theme.tint(0xffb5ada4),theme.tint(0xff47433e),
                theme.tint(0xff1b1918),theme.tint(0xff0d0e0e),theme.tint(0xff2a2725)};
    }
};

// Shared chrome keeps the three cabinet tabs in the same visual context
// when moving between the microphone editor and the IR loader.
struct CabButton final:juce::TextButton {
    using juce::TextButton::TextButton;
    CabPalette pal;
    bool primary=false;
    int tile=-1;
    int arrow=0;
    void paintButton(juce::Graphics& g,bool over,bool pressed)override{
        const bool active=getToggleState();
        auto r=getLocalBounds().toFloat();
        const auto ink=primary?pal.inset:active?pal.accent:pal.text;
        const auto bg=primary?pal.accent:active?pal.accent.withAlpha(.13f):pal.card;
        g.setColour(bg.interpolatedWith(ink,pressed?.25f:over?.12f:0.f));
        g.fillRoundedRectangle(r,6);
        g.setColour(hasKeyboardFocus(false)?pal.text:active||primary?pal.accent:pal.line);
        g.drawRoundedRectangle(r.reduced(.8f),6,1.3f);
        auto size=r.getHeight()*.42f;
        if(tile>=0){
            size=r.getHeight()*.099f;
            auto label=r.removeFromBottom(size*1.9f);
            g.drawImage(CabArt::image(tile),r.reduced(6),juce::RectanglePlacement::centred);
            r=label;
        }
        if(arrow){
            g.setColour((arrow==2?pal.accent:ink).withMultipliedAlpha(isEnabled()?1.f:.35f));
            auto c=r.getCentre();float a=size*.34f;
            if(arrow==2){
                auto x=r.getRight()-size*1.12f;
                g.drawLine(x-a,c.y-a*.5f,x,c.y+a*.5f,2);
                g.drawLine(x+a,c.y-a*.5f,x,c.y+a*.5f,2);
                r.removeFromRight(size*1.55f);
            }else{
                g.drawLine(c.x+arrow*a*.5f,c.y,c.x-arrow*a*.5f,c.y-a,2);
                g.drawLine(c.x+arrow*a*.5f,c.y,c.x-arrow*a*.5f,c.y+a,2);
                return;
            }
        }
        g.setColour(isEnabled()?ink:ink.withAlpha(.42f));
        g.setFont(juce::FontOptions(size,juce::Font::bold));
        g.drawFittedText(getButtonText(),r.reduced(3,0).toNearestInt(),juce::Justification::centred,1,.8f);
    }
};
}
