#pragma once
#include <array>
#include <cstdint>

namespace rift {
// Stable indices are stored in the session, separately from amp parameters.
struct Theme {
    using Colour=juce::Colour;
    static constexpr int count=4;
    const char* name;
    Colour accent,text,background;

    static const Theme& get(int index){
        static const Theme palettes[count]={
            {"Lava",0xffffa448,0xfff9ead4,0xff141313},
            {"Glacier",0xff71dbff,0xffe6f4ff,0xff101924,
             0xff456280,0xff023469,0xff117eed,0xffb7fbff},
            {"Verdigris",0xff60efb2,0xffffefc5,0xff0f1a17,
             0xff526d5b,0xff065039,0xff00b37d,0xffefffa7},
            {"Amethyst",0xffdf98ff,0xfff8eeff,0xff1a1125,
             0xff66537b,0xff491686,0xff9832eb,0xffffc9ee}
        };
        return palettes[index>=0 && index<count?index:0];
    }
    Colour tint(std::uint32_t argb) const noexcept {
        const Colour c(argb);
        if(original)return c;
        const int r=c.getRed(),g=c.getGreen(),b=c.getBlue();
        const int light=(100*r+128*g+28*b)>>8;
        // The panel contains warm metal, amber LEDs and incandescent seams.
        // Separate their tones by chroma so metal retains its own finish.
        const int heat=juce::jlimit(0,255,410*(r-b)/(r+14)-80);
        if(heat==0)return metal[light].withAlpha(c.getAlpha());
        return metal[light].interpolatedWith(glow[light],float(heat)/255).withAlpha(c.getAlpha());
    }
    juce::Image artwork(const juce::Image& lava) const {
        using namespace juce;
        if(original||!lava.isValid())return lava;
        // The address of a palette is unique for the lifetime of this plug-in.
        // Share a rendered surface across editors without altering the source.
        auto key=static_cast<int64>(reinterpret_cast<std::uintptr_t>(this));
        if(auto cached=ImageCache::getFromHashCode(key);cached.isValid())return cached;
        Image result(Image::RGB,lava.getWidth(),lava.getHeight(),false,SoftwareImageType{});
        {
            Image::BitmapData src(lava,Image::BitmapData::readOnly);
            Image::BitmapData dst(result,Image::BitmapData::writeOnly);
            for(int y=0;y<src.height;++y)
                for(int x=0;x<src.width;++x)
                    dst.setPixelColour(x,y,tint(src.getPixelColour(x,y).getARGB()));
        }
        ImageCache::addImageToCache(result,key);
        return result;
    }
private:
    using Ramp=std::array<Colour,256>;
    Ramp metal{},glow{};
    bool original=true;
    Theme(const char* label,std::uint32_t a,std::uint32_t t,std::uint32_t bg)
        :name(label),accent(a),text(t),background(bg){}
    Theme(const char* label,std::uint32_t a,std::uint32_t t,std::uint32_t bg,
          std::uint32_t steel,std::uint32_t deep,std::uint32_t body,std::uint32_t hot)
        :Theme(label,a,t,bg){
        original=false;
        auto fill=[](Ramp& ramp,int lo,int hi,Colour from,Colour to){
            for(int i=lo;i<=hi;++i)ramp[i]=from.interpolatedWith(to,float(i-lo)/(hi-lo));
        };
        fill(metal,0,20,juce::Colours::black,background);
        fill(metal,20,94,background,Colour(steel));
        fill(metal,94,247,Colour(steel),text);
        fill(metal,247,255,text,juce::Colours::white);
        fill(glow,0,40,juce::Colours::black,Colour(deep));
        fill(glow,40,112,Colour(deep),Colour(body));
        fill(glow,112,172,Colour(body),accent);
        fill(glow,172,218,accent,Colour(hot));
        fill(glow,218,255,Colour(hot),juce::Colours::white);
    }
};
}
