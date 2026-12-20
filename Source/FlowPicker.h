#pragma once
#include "GraphGear.h"
#include "ToneStatus.h"
#include "PedalGuide.h"
#include <array>
#include <functional>

namespace rift {
// A choice describes the sound only. The caller owns the insertion point
// (or node being replaced), even when navigating between families.
class FlowPicker final : public juce::Component {
    using Box=graph::Box;
    using G=graph::Graphics;
    using S=graph::String;
    using J=graph::Justify;
    using C=graph::Colour;
public:
    static constexpr int amps=pedalGuide::groups,cabs=amps+1;
    std::function<void()> cancel,split,tone;
    std::function<bool()> connected;
    std::function<void(int,int)> native;
    std::function<void(Pedal::Type)> pedal;

private:
    struct Choice {
        int group=-1,block=-1,model=0,entry=-1;
        bool parallel=false,online=false;
    };
    struct Tile final : juce::TextButton {
        Choice choice;
        S detail;
        juce::Image brand;
        graph::Palette colours;
        float scale=1;

        void drawBranch(G& g,Box b)const{
            auto p=b.getCentre();
            for(int i=0;i<2;++i){
                const float y=p.y+(i?11.f:-11.f);
                juce::Path wire;
                wire.startNewSubPath(p.x-25,p.y);
                wire.lineTo(p.x-19,p.y);wire.lineTo(p.x-11,y);
                wire.lineTo(p.x+11,y);wire.lineTo(p.x+19,p.y);
                wire.lineTo(p.x+25,p.y);
                g.setColour(colours.signal[i]);graph::stroke(g,wire,2);
                g.fillRoundedRectangle(p.x-6,y-4,12,8,2);
            }
        }
        void drawIcon(G& g,Box b)const{
            if(choice.online){
                g.setOpacity(1.f);g.drawImage(brand,b,juce::RectanglePlacement::centred);return;
            }
            if(choice.parallel){drawBranch(g,b);return;}
            if(choice.block>=0){
                ParallelState state;
                if(choice.block==Route::Amplifier)state.head=std::max(0,choice.model);
                if(choice.block==Route::Cabinet)state.values[cabType]=float(juce::jlimit(0,2,choice.model));
                graph::hardware(g,b,state,choice.block,choice.block==Route::Cabinet?std::max(0,choice.model-2):0,choice.model<0);
                return;
            }
            const auto& e=pedalGuide::entries[choice.entry];
            const auto tint=C(0xff000000u|pedalGuide::model(e).colour);
            const float size=std::min(b.getWidth()/44,b.getHeight()/70);
            G::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::scale(size).translated(
                b.getCentreX()-size*22,b.getCentreY()-size*35));
            const Box face{1,1,42,66};
            graph::plate(g,face.translated(0,2),colours.dark,colours.dark,4);
            g.setGradientFill(juce::ColourGradient(tint,4,0,tint.darker(.5f),36,66,false));
            g.fillRoundedRectangle(face,4);
            g.setColour(tint.brighter(.22f));g.drawRoundedRectangle(face,4,1);
            for(int i=0;i<3;i++){
                const float x=9+13*i;
                g.setColour(colours.dark);g.fillEllipse(x-5,6,10,10);
                g.setColour(colours.ink);g.drawLine(x,11,x+i*2-2,7,1.3f);
            }
            g.setColour(colours.dark.withAlpha(.84f));
            for(int i=0;i<7;i++){
                const float h=2+float((i*3+e.type)%7);
                g.drawLine(10+4*i,31-h,10+4*i,31+h,2);
            }
            g.setColour(colours.dark);g.fillEllipse(15,46,14,14);
            g.setColour(colours.ink);g.fillEllipse(17,48,10,10);
        }
        void paintButton(G& g,bool over,bool down)override{
            if(scale<=0)return;
            g.addTransform(juce::AffineTransform::scale(scale));
            auto b=(getLocalBounds().toFloat()/scale).reduced(1);
            const auto accent=colours.signal[0];
            const bool browse=choice.group>=0;
            auto fill=choice.parallel?colours.panel.interpolatedWith(accent,.08f):colours.raised;
            if(over||down)fill=fill.interpolatedWith(accent,down?.24f:.12f);
            graph::plate(g,b,fill,hasKeyboardFocus(false)?colours.ink:
                         over||down||choice.parallel?accent:colours.edge,8,1.3f);
            b.reduce(8,0);
            if(choice.group<0&&choice.block==Route::Amplifier&&choice.model>=0){
                auto art=b.removeFromTop(b.getHeight()-50.f).reduced(3,5);
                drawIcon(g,art);
                graph::label(g,b.removeFromTop(24),getButtonText(),19,colours.ink);
                graph::label(g,b,detail,15,colours.muted,J::centred,false);
                return;
            }
            const bool compact=browse||choice.parallel||choice.block==Route::Equalizer;
            const float art=compact?(choice.entry>=0?51.f:63.f):
                (choice.block==Route::Amplifier?107.f:choice.block==Route::Cabinet?91.f:66.f);
            auto icon=b.removeFromLeft(art).reduced(2,7);
            drawIcon(g,icon.withSizeKeepingCentre(icon.getWidth(),std::min(icon.getHeight(),compact?62.f:85.f)));
            b.removeFromLeft(7);
            if(browse||choice.online||choice.model<0){
                auto p=b.removeFromRight(14).getCentre();
                juce::Path arrow;
                arrow.startNewSubPath(p.x-2,p.y-5);arrow.lineTo(p.x+3,p.y);arrow.lineTo(p.x-2,p.y+5);
                g.setColour(accent);graph::stroke(g,arrow,2);
            }
            if(compact){
                auto top=b.withSizeKeepingCentre(b.getWidth(),44);
                graph::label(g,top.removeFromTop(24),getButtonText(),18,
                             choice.parallel?accent:colours.ink,J::centredLeft);
                graph::label(g,top,detail,15,colours.muted,J::centredLeft,false);
            }else{
                const bool effect=choice.entry>=0;
                auto text=b.withSizeKeepingCentre(b.getWidth(),effect?80.f:57.f);
                graph::label(g,text.removeFromTop(29),getButtonText(),21,colours.ink,J::centredLeft);
                g.setColour(colours.muted);g.setFont(juce::FontOptions(15.5f));
                g.drawFittedText(detail,text.toNearestInt(),effect?J::topLeft:J::centredLeft,effect?3:1,.82f);
            }
        }
    };

    graph::Palette palette;
    graph::Button back;
    std::array<Tile,pedalGuide::groups+4> tiles;
    int current=-1,used=0;
    bool replacing=false;
    float unit()const{return std::min(getWidth()/930.f,getHeight()/280.f);}
    static S familyName(int group){
        if(group==amps)return uiText("Amplifier","Усилитель");
        if(group==cabs)return uiText("Cabinet","Кабинет");
        return pedalGuide::families[group].text();
    }
    void add(Choice item,const S& id,const S& name,const S& detail,const S& tip={}){
        auto& t=tiles[used++];
        t.choice=item;t.colours=palette;t.detail=detail;
        if(item.online&&!t.brand.isValid())t.brand=toneLogo();
        t.setComponentID(id);t.setButtonText(name);t.setTitle(name+"  "+detail);
        t.setTooltip(tip);
        t.setVisible(true);t.repaint();
    }
    void types(){
        add({amps,Route::Amplifier,int(Head::Strike)},"flowAmps",familyName(amps),
            S(catalogueSize)+uiText(" amps · NAM · TONE3000"," усил. · NAM · TONE3000"));
        add({cabs,Route::Cabinet},"flowCabs",familyName(cabs),uiText("6 cabs + IR","6 моделей + IR"));
        add({-1,Route::Equalizer},"flowNative8",uiText("Graphic EQ","Эквалайзер"),uiText("9 bands","9 полос"));
        if(!replacing)add({-1,-1,0,-1,true},"flowSplit",uiText("+ Parallel","+ Параллель"),
                          uiText("Split into A and B","Две ветки A и B"));
        for(int id:pedalGuide::shelfOrder){
            int first=-1,n=0;
            S preview,all;
            for(int i=0;i<pedalGuide::count;i++){
                const auto& e=pedalGuide::entries[i];
                if(e.group!=id)continue;
                if(first<0)first=i;
                if(n++)all+=", ";
                all+=pedalGuide::model(e).name;
                if(n<=2)preview=all;
            }
            if(n>2)preview+="  +"+S(n-2);
            add({id,pedalGuide::entries[first].block,0,first},"flowGroup"+S(id),familyName(id),preview,all);
        }
    }
    void models(){
        if(current==amps){
            for(int id:catalogue)
                add({-1,Route::Amplifier,id},"flowAmp"+S(id),headNames[id],
                    singleChannel(id)?uiText("High gain","Хай-гейн"):"Clean / Crunch / Lead");
            add({-1,Route::Amplifier,-1},"flowNAM",uiText("NAM file","Файл NAM"),
                uiText("Open a local .nam file","Выбрать .nam на компьютере"));
            add({-1,Route::Amplifier,-1,-1,false,true},"flowTONE3000","TONE3000",
                connected&&connected()?uiText("Browse online models","Открыть онлайн-каталог"):
                                       uiText("Connect and browse models","Войти и выбрать модель"));
        }else if(current==cabs){
            for(int id=0;id<6;++id)
                add({-1,Route::Cabinet,id},"flowCab"+S(id),CabArt::name(id),uiText("Built-in cabinet","Встроенный кабинет"));
            add({-1,Route::Cabinet,-1},"flowIR","IR",uiText("Choose an impulse…","Выбрать импульс…"));
        }else{
            for(int i=0;i<pedalGuide::count;++i){
                const auto& e=pedalGuide::entries[i];
                if(e.group!=current)continue;
                const auto description=e.description.text();
                add({-1,e.block,0,i},e.chain()?"flowNative"+S(e.block):"flowPedal"+S(e.type),
                    pedalGuide::model(e).name,description.upToFirstOccurrenceOf(". ",true,false),description);
            }
        }
    }
    void showPage(int group){
        current=group>=0&&group<=cabs?group:-1;
        used=0;
        back.setVisible(current>=0);
        if(current<0)types();else models();
        for(int i=used;i<int(tiles.size());i++){
            tiles[i].setVisible(false);tiles[i].setComponentID({});
        }
        resized();repaint();
    }
    void select(int i){
        if(i>=used)return;
        const auto item=tiles[i].choice;
        if(item.group>=0)showPage(item.group);
        else if(item.online){if(tone)tone();}
        else if(item.parallel){if(split)split();}
        else if(item.block>=0){if(native)native(item.block,item.model);}
        else if(pedal)pedal(Pedal::Type(pedalGuide::entries[item.entry].type));
    }
public:
    FlowPicker(){
        setComponentID("flowPicker");
        setWantsKeyboardFocus(true);
        addChildComponent(back);back.setComponentID("flowBack");
        back.onClick=[this]{showPage(-1);};
        for(int i=0;i<int(tiles.size());++i){
            auto& t=tiles[i];
            addChildComponent(t);
            t.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            t.onClick=[this,i]{select(i);};
        }
    }
    void open(const graph::Palette& colours,bool replace,int group=-1){
        palette=colours;replacing=replace;
        back.palette=palette;back.glow=palette.signal[0];
        back.setButtonText(uiText("‹  All types","‹  К типам"));
        showPage(group);setVisible(true);
        if(isShowing())grabKeyboardFocus();
    }
    void paint(G& g)override{
        if(current<0||unit()<=0)return;
        auto r=back.getBounds().toFloat().translated(158*unit(),0).withWidth(500*unit());
        graph::label(g,r,familyName(current),19*unit(),palette.ink,J::centredLeft);
    }
    void resized()override{
        const float u=unit();
        if(u<=0||!used)return;
        auto area=getLocalBounds().toFloat()/u;
        constexpr float gap=7;
        auto grid=[&](Box b,int offset,int n,int cols){
            const int rows=(n+cols-1)/cols;
            const float h=(b.getHeight()+gap)/rows;
            for(int i=0;i<n;++i){
                const int row=i/cols;
                const float w=(b.getWidth()+gap)/std::min(cols,n-row*cols);
                auto& tile=tiles[offset+i];
                tile.scale=u;
                Box cell{b.getX()+w*(i%cols),b.getY()+h*row,w-gap,h-gap};
                tile.setBounds((cell*u).toNearestInt());
            }
        };
        if(current<0){
            const int hardware=used-pedalGuide::groups;
            grid(area.removeFromLeft(area.getWidth()*.25f),0,hardware,1);
            area.removeFromLeft(15);
            grid(area,hardware,pedalGuide::groups,3);
        }else{
            back.setBounds((area.removeFromTop(39).withWidth(142)*u).toNearestInt());
            area.removeFromTop(gap);
            if(current==amps){
                auto sources=area.removeFromBottom(90);
                area.removeFromBottom(gap);
                grid(area,0,catalogueSize,catalogueSize);
                grid(sources,catalogueSize,2,2);
            }else grid(area,0,used,used==4?2:std::min(used,3));
        }
    }
    bool keyPressed(const juce::KeyPress& key)override{
        if(key!=juce::KeyPress::escapeKey)return false;
        if(current>=0)showPage(-1);
        else if(cancel)cancel();
        return true;
    }
};
}
