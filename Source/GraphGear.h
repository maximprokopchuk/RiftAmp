#pragma once
#include "GraphPaint.h"
#include "GraphBlocks.h"
#include "CabArt.h"

extern "C" const unsigned char riftStompsBegin[],riftStompsEnd[];

namespace rift::graph {
// Hardware thumbnails share the live amplifier, speaker and EQ settings of
// the selected path. Keep the hardware colours independent of theme tint.
inline void hardware(Graphics& g,Box box,const ParallelState& s,int id,int cabinetVoice=0,
                     bool file=false,const juce::Image& badge={}){
    Graphics::ScopedSaveState save(g);
    g.setOpacity(1.f);
    const bool amp=id==Route::Amplifier,cab=id==Route::Cabinet,eq=id==Route::Equalizer;
    const float w=amp?100:cab?74:eq?86:46,h=amp?45:cab||eq?62:74;
    const float scale=std::min(box.getWidth()/w,box.getHeight()/h);
    g.addTransform(juce::AffineTransform::scale(scale).translated(
        box.getCentreX()-w*scale*.5f,box.getCentreY()-h*scale*.5f));
    const auto black=Colour(0xff100f10),silver=Colour(0xffd5d4cb);
    auto body=[&](Box b,Colour c,float radius){
        g.setColour(juce::Colours::black.withAlpha(.65f));g.fillRoundedRectangle(b.translated(1,3),radius);
        juce::ColourGradient grad(c.brighter(.5f),b.getX(),0,c.darker(.6f),b.getRight(),b.getBottom(),false);
        grad.addColour(.22,c);grad.addColour(.7,c.darker(.18f));
        g.setGradientFill(grad);g.fillRoundedRectangle(b,radius);
        g.setColour(c.brighter(.55f));g.drawRoundedRectangle(b,radius,1);
        g.setColour(black.withAlpha(.38f));g.drawRoundedRectangle(b.reduced(2),radius-1,1);
    };
    auto dial=[&](float x,float y,float d,float angle){
        const auto disk=centre({x,y},d,d);
        g.setColour(black);g.fillEllipse(disk.translated(.6f,1.3f));
        g.setGradientFill(juce::ColourGradient(Colour(0xff645d56),x-2,y-3,
                                               black,x+2,y+2,false));
        g.fillEllipse(disk);
        g.setColour(silver);
        g.drawLine(x,y,x+d*.42f*std::sin(angle),y-d*.42f*std::cos(angle),d*.11f);
    };
    if(amp){
        constexpr unsigned colours[]={0xffff9349,0xffcfb363,0xffaebac4,0xff7d9389,0xffd3a674,0xffff5140,0xffff853a};
        static_assert(std::size(colours)==headCount);
        const auto trim=file?Colour(0xff84e5cc):Colour(colours[s.head]);
        body({0,0,w,h},Colour(0xff312e2c),5);
        plate(g,{4,4,92,23},black,trim.darker(.7f),2);
        for(int i=0;i<30;i++){
            g.setColour(trim.withAlpha(.16f));g.drawLine(6+3*i,5,6+3*i,26,.8f);
        }
        if(badge.isValid()){
            g.setOpacity(1.f);g.drawImage(badge,Box(10,6,80,19),juce::RectanglePlacement::centred);
        }else label(g,{8,5,84,20},file?"NAM":headNames[s.head],14,silver);
        plate(g,{4,30,92,11},trim.darker(.25f),black,2);
        for(int i=0;i<7;i++)dial(11+12*i,35,6,(s.values[gain+i]-5.f)*.42f);
        g.setColour(Colour(0xffffefae));g.fillEllipse(87,33,4,4);
    }else if(cab){
        const int type=cabinetVoice?2+cabinetVoice:int(s.values[cabType]);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        if(file){
            g.drawImage(CabArt::image(0),Box(0,0,36,h));
            g.drawImage(CabArt::image(1),Box(38,0,36,h));
        }else g.drawImage(CabArt::image(type),Box(0,0,w,h));
    }else if(eq){
        body({0,0,w,h},Colour(0xff555250),4);
        plate(g,{4,4,w-8,h-8},black,silver.withAlpha(.26f),2);
        for(int i=0;i<9;i++){
            const float x=10+i*8.25f,y=h/2-s.values[band0+i]*1.48f;
            g.setColour(silver.withAlpha(.32f));g.drawLine(x,9,x,h-9,1.2f);
            g.setColour(silver);g.fillRoundedRectangle(x-3,y-3,6,6,1);
            g.setColour(Colour(0xffda670f));g.drawLine(x-3,y,x+3,y,2);
        }
    }else{
        const auto image=juce::ImageCache::getFromMemory(riftStompsBegin,int(riftStompsEnd-riftStompsBegin));
        const int frame=id<6?id:id-3;
        const int x[]={192,544,895},y[]={239,706,1177};
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(image,0,0,int(w),int(h),x[frame%3]-155,y[frame/3]-227,310,454);
    }
}
}
