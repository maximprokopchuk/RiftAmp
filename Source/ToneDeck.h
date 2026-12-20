#pragma once
#include "CabArt.h"
#include "ToneStatus.h"

namespace rift {
// A NAM capture takes the place of the native preamp. Keep the four real
// input/output controls below it accessible on every skin.
class ToneDeck final:public Component {
    Processor& proc;
    OnlineTone tone;
    Image logo=toneLogo();
    CabPalette pal=CabPalette::from(Theme::get(0));
    CabButton choose{"Choose model"},native{"Built-in amp"},cab{"Cab"},pin{"Pin pack"};
    String bypass,localFile;
    bool enabled=false,pinned=false,russian=false;
    int skin=-1;
    float scale()const{return jmin(getWidth()/1536.f,getHeight()/664.f);}
    Point<float> origin()const{return {(getWidth()-1536*scale())*.5f,(getHeight()-664*scale())*.5f};}
public:
    std::function<void()> browse;
    explicit ToneDeck(Processor& p):proc(p){
        setComponentID("toneDeck");setOpaque(true);
        for(auto* button:{&choose,&native,&cab,&pin}){
            button->setComponentID(button->getButtonText());
            button->setMouseCursor(MouseCursor::PointingHandCursor);
            addAndMakeVisible(button);
        }
        choose.primary=true;
        choose.onClick=[this]{if(browse)browse();};
        native.onClick=[this]{
            auto setup=proc.rig.setup();
            if(setup.nam){setup.nam=false;proc.configureRig(setup);}
        };
        cab.onClick=[this]{proc.toggleBlock(Route::Cabinet);refresh();};
        pin.onClick=[this]{
            const auto ref=proc.rig.currentTone().reference();
            if(!ref)return;
            proc.toneBookmark=proc.toneBookmark.load()==ref?0:ref;
            proc.dirty();refresh();
        };
    }
    const String& modelName()const{return hasTone()?tone.model:localFile;}
    bool hasCapture()const{return hasTone()||localFile.isNotEmpty();}
    bool hasTone()const{return tone.pack>0;}
    void refresh(const RigSetup* setup=nullptr){
        // Panel already fetched this snapshot on a rig revision. Keep just
        // the display name to avoid copying large models on every UI tick.
        const bool changed=setup!=nullptr;
        if(changed){
            tone=proc.rig.currentTone();
            localFile=setup->nam&&!setup->files[2].online?setup->files[2].name:String();
        }
        if(!hasCapture())return;
        const auto off=toneBypass(proc);
        const auto on=proc.enabledBlock(Route::Cabinet);
        const auto saved=proc.toneBookmark.load()==tone.reference();
        if(!changed&&on==enabled&&off==bypass&&saved==pinned&&russian==uiRussian()&&skin==proc.skin.load())return;
        skin=proc.skin.load();pal=CabPalette::from(Theme::get(skin));
        for(auto* b:{&choose,&native,&cab,&pin})b->pal=pal;
        russian=uiRussian();enabled=on;pinned=saved;bypass=off;
        setTitle(hasTone()?tone.title+" / "+tone.model+" / A"+String(tone.architecture):localFile);
        pin.setVisible(hasTone());
        choose.setButtonText(hasTone()?uiText("Choose model","Выбрать модель"):uiText("All amps","Все усилители"));
        native.setButtonText(uiText("Use built-in amp","Встроенный усилитель"));
        cab.setButtonText(on?uiText("Turn off RIFT Cab","Отключить кабинет"):uiText("Turn on RIFT Cab","Включить кабинет"));
        pin.setButtonText((pinned?uiText("Unpin A","Открепить A"):uiText("Pin A","Закрепить A"))+String(tone.architecture));
        pin.setToggleState(saved,dontSendNotification);
        repaint();
    }
    void resized()override{
        auto put=[&](Component& child,int x,int y,int w,int h){
            child.setBounds((Rectangle<float>(float(x),float(y),float(w),float(h))*scale()+origin()).toNearestInt());
        };
        put(choose,465,337,333,65);put(native,821,337,368,65);
        put(cab,1089,453,348,63);put(pin,1089,550,348,63);
    }
    void paint(Graphics& g)override{
        g.fillAll(pal.inset);
        g.addTransform(AffineTransform::scale(scale()).translated(origin()));
        auto draw=[&](String text,int x,int y,int w,int h,float size,Colour colour,int lines=1,bool bold=true){
            Rectangle<int> area{x,y,w,h};
            Graphics::ScopedSaveState save(g);if(!g.reduceClipRegion(area))return;
            g.setColour(colour);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
            g.drawFittedText(text,area,Justification::centredLeft,lines,.84f);
        };
        g.setGradientFill(ColourGradient(pal.card,0,20,pal.panel,0,480,false));
        g.fillRoundedRectangle(56,24,1424,616,23);
        g.setColour(pal.line);g.drawRoundedRectangle(56,24,1424,616,23,2);
        g.fillRect(96,428,1344,2);g.fillRect(96,532,1344,1);
        auto cover=Rectangle<float>(96,62,338,338);
        g.setColour(pal.inset);g.fillRoundedRectangle(cover,14);
        if(tone.cover.isValid()){
            Graphics::ScopedSaveState save(g);Path path;path.addRoundedRectangle(cover,14);g.reduceClipRegion(path);
            g.setOpacity(1.f);g.drawImage(tone.cover,cover,RectanglePlacement::centred);
        }else{
            for(int i=-18;i<=18;++i){
                float height=18+62*std::abs(std::sin(i*.46f))*std::exp(-.003f*i*i);
                g.setColour(pal.accent.withAlpha(.95f-.032f*std::abs(i)));
                g.fillRoundedRectangle(263.f+i*8,231.f-height,4.f,height*2,2);
            }
        }
        g.setOpacity(1.f);
        if(hasTone())g.drawImageWithin(logo,465,58,242,43,RectanglePlacement::centred);
        else draw(uiText("LOCAL NAM","ЛОКАЛЬНЫЙ NAM"),465,58,274,43,30,pal.accent);
        const auto live=bypass.isEmpty();
        const auto led=live?Colour(0xff81e8b3):pal.accent;
        g.setColour(led);g.fillEllipse(752.f,72.f,15.f,15.f);
        draw(live?uiText("ACTIVE","АКТИВНА"):bypass,782,56,652,46,27,led);
        if(!hasTone()){
            draw(localFile,464,125,968,116,46,pal.text,2);
            draw(uiText("This capture replaces the amp and its tone controls.",
                        "Модель заменяет усилитель и его регуляторы тембра."),
                 465,249,958,71,29,pal.sub,2,false);
        }else{
            draw(tone.title,464,109,969,86,42,pal.text,2);
            const auto gear=tone.includesCab()?uiText("Amp + Cab","Усилитель + кабинет"):tone.gear;
            draw("@"+tone.creator+"    /    "+gear+"    /    NAM A"+String(tone.architecture)+
                 (tone.license.isEmpty()?String():"    /    "+tone.license),465,195,960,39,26,pal.sub,1,false);
            draw(tone.model,465,239,960,84,38,pal.accent,2);
        }
        draw(enabled?uiText("RIFT CAB ON","КАБИНЕТ RIFT ВКЛ."):uiText("RIFT CAB OFF","КАБИНЕТ RIFT ВЫКЛ."),
             98,442,958,38,25,enabled&&tone.includesCab()?pal.accent:pal.text);
        draw(tone.includesCab()?toneCabHint(true,enabled):
             uiText("Use RIFT Cab for models without a speaker.","Для модели без динамика включи кабинет RIFT."),
             98,478,963,41,26,pal.sub,1,false);
        if(!hasTone()){
            draw(uiText("Use All amps to change captures or return to an amp. The original file stays on disk.",
                        "В разделе «Все усилители» можно сменить модель или вернуться к усилителю. Файл останется на диске."),
                 98,543,1328,78,27,pal.sub,2,false);
            return;
        }
        draw(pinned?uiText("PACK PINNED   /   SESSION ONLY","НАБОР ЗАКРЕПЛЁН   /   ЗВУК НА ВРЕМЯ СЕССИИ"):
                    uiText("SESSION ONLY","ТОЛЬКО В ЭТОЙ СЕССИИ"),98,541,955,38,25,pal.text);
        draw(pinned?uiText("Reopen the pinned pack and load the model next time.","При следующем открытии загрузи модель из закладки."):
                    uiText("Pin this pack to find it again. The model stays out of project files.","Закрепи набор для быстрого доступа. Модель не сохраняется в проекте."),
             98,577,960,40,26,pal.sub,1,false);
    }
};
}
