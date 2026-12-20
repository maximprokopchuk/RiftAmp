#pragma once
#include "PowerParameters.h"
#include "Theme.h"
#include "CabArt.h"
#include "AssetList.h"

namespace rift {
// All indicator and control geometry shares a uniformly scaled design space.
class PowerView final : public juce::Component,private juce::Timer {
    using Bank=PowerParameters;
    using Studio=StudioParameters;
    static constexpr int pageCount=4,stripCount=9+Studio::Count-2;
    using Box=juce::Rectangle<float>;
    using Pt=juce::Point<float>;
    using G=juce::Graphics;
    using C=juce::Colour;
    using S=juce::String;
    using Param=juce::RangedAudioParameter;
    static constexpr float width=960,height=674;
    using Palette=CabPalette;
    Palette p;
    static Box centred(float x,float y,float w,float h){return {x-w/2,y-h/2,w,h};}
    static void rect(G& g,Box b,C colour,float radius=0){
        g.setColour(colour);g.fillRoundedRectangle(b,radius);
    }
    static void line(G& g,float x,float y,float u,float v,C colour,float thick=1){
        g.setColour(colour);g.drawLine(x,y,u,v,thick);
    }
    static void disc(G& g,float x,float y,float r,C colour){
        g.setColour(colour);g.fillEllipse(centred(x,y,r*2,r*2));
    }
    static void text(G& g,Box b,const S& value,float size,C colour,bool heavy=true,
                     int align=juce::Justification::centredLeft,float tracking=.01f){
        g.setColour(colour);
        g.setFont(juce::Font(juce::FontOptions(size,heavy?juce::Font::bold:juce::Font::plain))
                    .withExtraKerningFactor(tracking));
        g.drawFittedText(value,b.toNearestInt(),juce::Justification(align),1,.8f);
    }
    static void wash(G& g,float x,float y,float radius,C col){
        g.setGradientFill(juce::ColourGradient(col,x,y,col.withAlpha(0.f),x+radius,y,true));
        g.fillEllipse(centred(x,y,2*radius,2*radius));
    }
    using Key=CabButton;
    struct Strip final:juce::Slider {
        Palette pal;
        bool blend=false;
        void paint(G& g)override{
            auto b=getLocalBounds().toFloat();
            float t=float(valueToProportionOfLength(getValue()));
            const float y=b.getCentreY(),r=b.getHeight()*.21f;
            float x=r+t*(b.getWidth()-2*r);
            auto ink=pal.accent;
            rect(g,{r,y-r*.29f,b.getWidth()-r*2,r*.58f},pal.line,3);
            if(blend){
                rect(g,{r,y-r*.29f,r*1.4f,r*.58f},ink,3);
                rect(g,{b.getWidth()-2.4f*r,y-r*.29f,r*1.4f,r*.58f},micB,3);
            }else rect(g,{r,y-r*.29f,x-r,r*.58f},ink,3);
            disc(g,x,y,r,pal.text);
            if(isMouseOverOrDragging()||hasKeyboardFocus(false)){
                g.setColour(ink);g.drawEllipse(centred(x,y,r*2.7f,r*2.7f),1.6f);
            }
        }
    };
    inline static const C micB{0xff87dacf};
    Processor& proc;
    Bank& bank;
    Key tabs[pageCount],done,reset,buttons[6],models[8];
    Key dualPage,cabSwitch,previousCab,nextCab,chooseCab,singleCab;
    static constexpr int sharedIDs[]={rift::lowCut,rift::highCut,rift::space};
    Strip sliders[stripCount],shared[3];
    std::array<std::unique_ptr<juce::SliderParameterAttachment>,3> sharedLinks;
    bool gallery=false,globalOff=false,laneMuted=false,russian=false;
    S error,irName,embedded,pairNames[2];
    bool singleIR=false;
    Key addIR,forgetIR;
    juce::ComboBox userIR;
    juce::StringArray paths;
    std::unique_ptr<juce::FileChooser> wavPicker;
    void populate(){
        paths=AssetList::read();
        userIR.clear(juce::dontSendNotification);
        if(embedded.isNotEmpty())userIR.addItem(uiText("Project  /  ","Проект  /  ")+embedded,1);
        for(int i=0;i<paths.size();++i){
            juce::File f(paths[i]);
            userIR.addItem(f.getFileName()+"   /   "+f.getParentDirectory().getFileName(),2+i);
        }
        userIR.setSelectedId(singleIR?1:0,juce::dontSendNotification);
        forgetIR.setEnabled(false);
    }
    bool returnToStock(){
        auto s=proc.rig.setup();
        s.singleIR=false;s.dual=false;
        const auto ok=proc.configureRig(s);
        error=ok?S():proc.rig.status().error;
        return ok;
    }
    std::array<float,3> sharedValues{};
    std::array<std::unique_ptr<juce::SliderParameterAttachment>,stripCount> links;
    int page=0,stamp=-1,drag=-1;
    Pt grab;
    bool nam=false,dual=false,disabled=false;
    int lastHead=-1,lastCab=-1;
    std::array<float,Bank::Count> previous{};
    std::array<float,Studio::Count> extra{};
    float lastMix=-1,lastBlend=-1;
    float scale()const{return juce::jmax(.01f,juce::jmin((getWidth()-18.f)/width,(getHeight()-14.f)/height));}
    Pt origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Pt local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    juce::Rectangle<int> pixels(Box b)const{return (b*scale()+origin()).toNearestInt();}
    static void put(Param* v,float x){
        v->beginChangeGesture();v->setValueNotifyingHost(v->convertTo0to1(x));v->endChangeGesture();
    }
    bool isCab()const{return page==1||page==2;}
    int chosenCab()const{
        int voice=int(bank.read(Bank::Voice));
        return voice?voice+2:int(proc.read(rift::cabType));
    }
    void select(int option){
        if(page){
            if(singleIR&&!returnToStock()){refresh(true);return;}
            error.clear();
            if(option<3)put(proc.pars[rift::cabType],float(option));
            put(bank.values[Bank::Voice],float(option<3?0:option-2));
            gallery=false;
        }else put(bank.values[Bank::Tube],float(option));
        refresh(true);
    }
    void restorePage(){
        if(page==3){
            bank.studio.reset(true,Studio::Grid);
        }else if(page==2){
            bank.studio.reset(true,Studio::Early,Studio::Damping+1);
            auto* room=proc.pars[rift::space];
            put(room,room->convertFrom0to1(room->getDefaultValue()));
        }else if(page==1){
            if(singleIR&&!returnToStock()){refresh(true);return;}
            bank.studio.reset(true,Studio::MicA,Studio::Early);
            bank.reset(true,Bank::Voice,Bank::Voice+1);bank.reset(true,Bank::DynPos);
            for(int id:{rift::mic,rift::cabType,rift::lowCut,rift::highCut,rift::space}){
                auto* control=proc.pars[id];
                put(control,control->convertFrom0to1(control->getDefaultValue()));
            }
        }else{
            bank.reset(true,Bank::Tube,Bank::Tube+1);
            bank.reset(true,Bank::Sag,Bank::DynPos);
        }
        refresh(true);
    }
    void refresh(bool force){
        const int head=proc.ampModel->getIndex(),cab=int(proc.read(rift::cabType));
        const auto mix=proc.read(rift::mic);
        const bool off=!proc.enabledBlock(page==1||page==2?Route::Cabinet:Route::Amplifier);
        if(stamp!=proc.rig.revision.load()){
            stamp=proc.rig.revision.load();
            auto state=proc.rig.setup();
            nam=state.nam;dual=state.dual;singleIR=state.singleIR;force=true;
            embedded=state.files[0].name;
            pairNames[0]=CabArt::slotName(state.a,embedded);
            pairNames[1]=CabArt::slotName(state.b,state.files[1].name);
            irName=singleIR?embedded:S();
            if(singleIR)finishDrag();
            if(dual){gallery=false;finishDrag();}
        }
        bool changed=force||head!=lastHead||cab!=lastCab||mix!=lastMix||disabled!=off;
        if(dual&&lastBlend!=proc.cabBlend->get()){lastBlend=proc.cabBlend->get();changed=true;}
        const bool bypass=proc.read(rift::power)<.5f;
        if(globalOff!=bypass){globalOff=bypass;changed=true;}
        const bool muted=CabArt::laneMuted(proc);
        if(laneMuted!=muted){laneMuted=muted;changed=true;}
        if(russian!=uiRussian()){russian=uiRussian();changed=true;}
        for(int i=0;i<3;i++){
            float v=proc.read(sharedIDs[i]);
            if(sharedValues[i]!=v){sharedValues[i]=v;changed=true;}
        }
        for(int i=0;i<Bank::Count;++i){
            const auto v=bank.read(i);
            if(previous[i]!=v){previous[i]=v;changed=true;}
        }
        for(int i=0;i<Studio::Count;++i){
            const auto v=bank.studio.read(i);
            if(extra[i]!=v){extra[i]=v;changed=true;}
        }
        if(!changed)return;
        for(int i=0;i<8;++i)
            models[i].setToggleState(i%4==int(extra[i/4]),juce::dontSendNotification);
        for(int i=9;i<stripCount;++i)
            sliders[i].setValue(extra[Studio::Early+i-9],juce::dontSendNotification);
        lastHead=head;lastCab=cab;lastMix=mix;disabled=off;
        int choice=page?(previous[Bank::Voice]==0?cab:int(previous[Bank::Voice])+2):int(previous[Bank::Tube]);
        for(int i=0;i<6;++i)buttons[i].setToggleState((!page||!singleIR)&&i==choice,juce::dontSendNotification);
        for(int i=0;i<9;++i)sliders[i].setValue(i==8?mix:previous[Bank::Sag+i],juce::dontSendNotification);
        updateControls();repaint();
    }
    void updateControls(){
        const bool one=page==1&&!dual&&!gallery;
        const bool mics=one&&!singleIR;
        addIR.setVisible(gallery||one);
        addIR.setButtonText(gallery?uiText("Import WAV","Импорт WAV"):"+ IR WAV");
        addIR.setTitle(uiText("Import WAV impulse","Добавить импульс WAV"));
        addIR.setTooltip(uiText("Load a WAV in slot 1 as a single cabinet.","Загрузить WAV в слот 1 как одиночный кабинет."));
        userIR.setVisible(gallery);forgetIR.setVisible(gallery);
        userIR.setTextWhenNothingSelected(uiText("My IRs  /  Choose a WAV","Мои IR  /  Выбрать WAV"));
        userIR.setTextWhenNoChoicesAvailable(uiText("Use Import WAV to add an IR","Добавь IR кнопкой «Импорт WAV»"));
        forgetIR.setButtonText(uiText("Remove from list","Убрать из списка"));
        addIR.setBounds(pixels(importBounds()));
        tabs[0].setButtonText(uiText("Power amp","Оконечник"));
        tabs[1].setButtonText(CabArt::tab(0));dualPage.setButtonText(CabArt::tab(1));
        tabs[2].setButtonText(CabArt::tab(2));
        tabs[3].setButtonText(uiText("Iron","Трансформатор"));
        done.setButtonText(gallery?uiText("Back","Назад"):CabArt::closeLabel(fromChain&&fromChain()));
        reset.setButtonText(uiText("Reset page","Сбросить"));
        reset.setVisible(!gallery&&!(page==1&&dual));
        for(int i=0;i<pageCount;++i){
            tabs[i].setVisible(isCab()==(i==1||i==2));
            tabs[i].setToggleState(page==i,juce::dontSendNotification);
        }
        dualPage.setVisible(isCab());
        cabSwitch.setVisible(isCab());
        cabSwitch.setToggleState(!disabled,juce::dontSendNotification);
        cabSwitch.setButtonText(CabArt::powerLabel(!disabled));
        previousCab.setVisible(one);nextCab.setVisible(one);chooseCab.setVisible(one);
        chooseCab.setButtonText(singleIR?irName:CabArt::name(chosenCab()));
        chooseCab.setTitle(uiText("Choose cabinet or IR","Выбрать кабинет или IR"));
        chooseCab.setTooltip(chooseCab.getTitle()+"  /  "+chooseCab.getButtonText());
        previousCab.setTitle(uiText("Previous cabinet","Предыдущий кабинет"));
        nextCab.setTitle(uiText("Next cabinet","Следующий кабинет"));
        singleCab.setVisible(page==1&&!gallery&&(dual||singleIR));
        singleCab.setButtonText(uiText("Use ","Выбрать ")+CabArt::name(chosenCab()));
        for(int i=0;i<6;++i){
            buttons[i].tile=gallery?i:-1;
            buttons[i].setVisible(gallery||(page==0&&i<4));
            if(gallery)buttons[i].setButtonText(CabArt::name(i));
            else if(!page&&i<4)buttons[i].setButtonText(PowerSettings::tubes[i]);
        }
        static constexpr const char* micNames[]={"Динамич.","Ленточный","Конденс.","Дикторский"};
        for(int i=0;i<8;++i){
            models[i].setVisible(mics);
            models[i].setButtonText(uiText(StudioSettings::mics[i%4],micNames[i%4]));
            models[i].setTitle(uiText("Mic ","Микрофон ")+S(1+i/4)+" "+models[i].getButtonText());
        }
        for(int i=0;i<stripCount;++i)
            sliders[i].setVisible(i<4?page==0:i<9?mics:i<13?page==2:page==3);
        for(int i=0;i<3;++i)shared[i].setVisible(one||(page==2&&i==2));
    }
    Box importBounds()const{return gallery?Box(594,517,144,48):Box(817,116,108,46);}
    void timerCallback()override{refresh(false);}
    void finishDrag(){
        if(drag<0)return;
        bank.values[Bank::DynPos+drag]->endChangeGesture();
        bank.values[Bank::DynDist+drag]->endChangeGesture();
        drag=-1;
    }
    static Box front(){return {40,95,412,412};}
    Pt capsule(int i)const{
        auto cone=CabArt::cones[chosenCab()];
        auto b=front();
        return b.getPosition()+Pt(
            (i?cone.right:cone.left)+(i?1:-1)*cone.radius*bank.read(Bank::DynPos+i)*.01f,
            cone.y-.09f+(bank.read(Bank::DynDist+i)-2.f)*.005f)*b.getWidth();
    }
    int hit(Pt pos)const{
        if(page==1&&!gallery&&!dual&&!singleIR&&front().contains(pos))for(int i=0;i<2;++i){
            const auto c=capsule(i);
            if(Box(c.x-24,c.y-24,48,141).contains(pos))return i;
        }
        return -1;
    }
    void screw(G& g,float x,float y)const{
        disc(g,x,y,8,C(0xff030406));disc(g,x,y,6,C(0xff45494d));disc(g,x,y,4.7f,C(0xff282d31));
        line(g,x-3,y+3,x+3,y-3,C(0xff0a0a0a),2);
    }
    void tube(G& g,float x,float y,C light,int family,float bias,float sag)const{
        G::ScopedSaveState save(g);
        g.addTransform(juce::AffineTransform::translation(x,y));
        const float radius=family==3?77.f:family==2?72.f:63.f;
        wash(g,0,-94,124,light.withAlpha(.11f));
        // Tapered glass, inner plate, cathode wires and the heater.
        const C steel(0xff727878),dark(0xff181b1e);
        juce::Path glass;
        glass.startNewSubPath(-59,40);
        glass.cubicTo(-59,22,-radius,12,-radius,-26);
        glass.lineTo(-radius,-201);
        glass.cubicTo(-radius,-238,-26,-228,-9,-242);
        glass.quadraticTo(0,-253,9,-242);
        glass.cubicTo(26,-228,radius,-238,radius,-201);
        glass.lineTo(radius,-26);glass.cubicTo(radius,12,59,22,59,40);glass.closeSubPath();
        juce::ColourGradient surround(steel.withAlpha(.56f),-radius,0,C(0xff383c3e),radius,0,false);
        surround.addColour(.11,C(0xff252729));surround.addColour(.42,C(0xff0a0b0c));
        surround.addColour(.78,C(0xff1a1b1b));surround.addColour(.94,C(0xff55585c));
        g.setGradientFill(surround);g.fillPath(glass);
        g.setColour(C(0xff939999));g.strokePath(glass,juce::PathStrokeType(1.7f));
        for(float dx:{-38.f,-17.f,17.f,38.f}){
            line(g,dx,-204,dx,35,C(0xff94918b),4);
            line(g,dx+2,-200,dx+2,35,dark,2);
        }
        rect(g,{-43,-179,86,158},C(0xff121315),4);
        for(float j:{-184.f,-23.f}){
            rect(g,{-51,j,102,7},steel,3);rect(g,{-49,j,97,2},C(0xffbebbb0),1);
        }
        for(float dx:{-29.f,14.f}){
            rect(g,{dx,-174,16,148},C(0xff373a39),2);
            for(int j=0;j<13;++j)
                line(g,dx,-166+j*11,dx+16,-166+j*11,C(0xff161819),3);
        }
        wash(g,0,-41,94,light.withAlpha(.23f+.028f*bias));
        wash(g,0,-175,54,light.withAlpha(.22f));
        for(float dx:{-6.f,6.f}){
            line(g,dx,-198,dx,-8,light.withAlpha(.36f),6);
            line(g,dx,-198,dx,-8,light,2.4f);
        }
        for(int i=0;i<21;++i)line(g,-14,-169+7*i,14,-165+7*i,light.withAlpha(.8f),1.5f);
        wash(g,0,-17,48,light.withAlpha(.56f));
        for(float dx:{-23.f,0.f,23.f}){
            wash(g,dx,1,25,light.withAlpha(.42f+sag*.028f));
            line(g,dx-6,9,dx,-9,light,3);line(g,dx,-9,dx+6,9,light,3);
        }
        rect(g,{-radius+6,-210,5,205},C(0x61fafafa),2);
        rect(g,{-radius+14,-203,2,127},C(0x61fafafa),1);
        rect(g,{radius-13,-196,3,111},C(0x45fafafa),1);
        rect(g,{-62,26,124,52},C(0xff111315),8);rect(g,{-62,29,124,5},steel,1);
        line(g,-57,75,57,75,C(0xff67696a),2);
        text(g,{-55,37,110,34},family?PowerSettings::tubes[family]:"RIFT",24,p.text,true,juce::Justification::centred,.14f);
    }
    // Render a synthetic 80 Hz burst through the same envelope and iron
    // model as the amp. The graph never reads audio-thread state.
    void drawCycle(G& g,bool active)const{
        auto settings=bank.snapshot();
        if(!active)settings.studio={};
        PowerCurve curve;curve.update(settings,1);
        HeadSettings head;head.prepare(Head(lastHead),48000);
        head.iron.setRecovery(settings.studio.recovery);
        PowerEnvelope envelope;
        juce::Path trace;
        constexpr int cycle=600;
        float sag=0;
        for(int i=0;i<cycle*7;++i){
            const int pos=i%cycle;
            const float x=1.45f*std::sin(pos*(2*pi/cycle));
            const float draw=std::abs(x);
            sag+=.001f*(draw-sag);
            const float y=envelope.tick(x,draw,sag,.38f,curve,head.quick,head.slow,head.iron);
            if(i<cycle*6)continue;
            const float u=65+362.f*pos/(cycle-1);
            const float v=470-45*std::clamp(y,-1.45f,1.45f);
            if(!pos)trace.startNewSubPath(u,v);
            else trace.lineTo(u,v);
        }
        g.setColour(active?p.accent:p.sub);
        g.strokePath(trace,juce::PathStrokeType(active?2.7f:1.55f));
    }
    void ironPanel(G& g)const{
        const C steel(0xff515356),dark(0xff101011);
        const C wire[]={C(0xffb1452f),C(0xffbf9044),C(0xff878e92),C(0xff48656e)};
        for(int i=0;i<4;i++){
            const float x=i<2?115:377,d=i<2?-1:1,y=i%2?277:183;
            juce::Path path;path.startNewSubPath(x,y);
            path.cubicTo(x+65*d,y,x+12*d,y-48,x+38*d,126);
            g.setColour(C(0xff050505));g.strokePath(path,juce::PathStrokeType(10));
            g.setColour(wire[i]);g.strokePath(path,juce::PathStrokeType(7));
            g.setColour(C(0x55ffffff));g.strokePath(path,juce::PathStrokeType(2));
        }
        rect(g,{91,149,310,180},dark,9);
        juce::ColourGradient plate(steel,246,148,dark,246,322,false);
        plate.addColour(.28,C(0xff777675));plate.addColour(.31,C(0xff414146));
        plate.addColour(.73,C(0xff24272a));plate.addColour(.78,steel);
        g.setGradientFill(plate);g.fillRoundedRectangle(95,150,302,172,8);
        for(float x:{111.f,381.f})for(float y:{166.f,306.f})screw(g,x,y);
        rect(g,{126,136,240,200},C(0xff202123),7);
        for(int i=0;i<47;i++){
            const float y=143+i*4.f;
            line(g,129,y,363,y,i%3?steel:C(0xff767878),1.2f);
            line(g,129,y+2,363,y+2,C(0xff080909),1.4f);
        }
        rect(g,{146,169,200,134},C(0xff080909),4);
        for(float x:{150.f,324.f}){
            rect(g,{x,171,18,129},steel,3);
            rect(g,{x+4,173,10,125},dark,3);
        }
        juce::ColourGradient copper(C(0xff4d2211),246,177,C(0xff67240e),246,295,false);
        copper.addColour(.09,C(0xffb95a22));copper.addColour(.26,C(0xffffb16a));
        copper.addColour(.38,C(0xffbc561f));copper.addColour(.64,C(0xff88300d));
        copper.addColour(.94,C(0xffea7530));
        g.setGradientFill(copper);g.fillRoundedRectangle(165,177,162,118,6);
        for(int i=0;i<39;i++){
            float x=168+4.f*i;
            line(g,x,178,x+3,294,C(0x99401a0c),2.f);
            line(g,x+1,179,x+4,293,C(0x77ffdcae),1.1f);
        }
        wash(g,246,232,101,C(0xffff7e36).withAlpha(.0035f*extra[Studio::Iron]));
        rect(g,{187,217,118,45},C(0xff201a16),4);
        g.setColour(C(0xff938170));g.drawRoundedRectangle({189,219,114,41},4,1);
        text(g,{191,220,110,39},S(headNames[lastHead]).toUpperCase(),18,C(0xffe6d9c4),
             true,juce::Justification::centred,.07f);
        text(g,{64,353,154,33},uiText("80 Hz TEST","ТЕСТ 80 Гц"),17,p.sub,true,juce::Justification::centredLeft,.08f);
        line(g,253,370,273,370,p.sub,2);text(g,{280,353,63,33},uiText("Dry","Вход"),17,p.sub);
        line(g,342,370,362,370,p.accent,2);text(g,{369,353,63,33},uiText("Iron","Выход"),17,p.accent);
        rect(g,{55,392,382,156},C(0xff070809),6);
        for(int i=0;i<=10;i++)line(g,65+36.2f*i,402,65+36.2f*i,538,p.line.withAlpha(.46f));
        for(int j=0;j<=6;j++)line(g,65,402+22.67f*j,427,402+22.67f*j,p.line.withAlpha(j==3?.94f:.46f));
        drawCycle(g,false);drawCycle(g,true);
    }
    void roomPlan(G& g)const{
        using J=juce::Justification;
        const float sizeValue=extra[Studio::Size],wet=extra[Studio::Early]*.01f;
        const float left=62,right=430,top=186,bottom=474;
        text(g,{66,124,360,46},uiText("ROOM PLAN","ПЛАН КОМНАТЫ"),18,p.sub,true,J::centred,.14f);
        line(g,left,174,right,174,p.sub);
        for(float x:{left,right})line(g,x,167,x,181,p.sub);
        rect(g,{205,160,82,28},p.inset,2);
        text(g,{205,158,82,31},S(sizeValue,1)+uiText(" m"," м"),19,p.text,true,J::centred);
        const C edge(0xff171717),wood(0xff4a392e);
        rect(g,{left,top,right-left,bottom-top},wood,4);
        for(int i=0;i<24;i++){
            float y=top+i*12;
            rect(g,{left,y,368,11},wood.brighter((i*3%7)*.035f));
            for(int j=0;j<3;++j)line(g,left+22+(i*29%70)+128*j,y,left+22+(i*29%70)+128*j,y+11,wood);
        }
        // Corner traps and absorption panels around the live area.
        for(int i=0;i<4;i++){
            float x=i&1?right:left,y=i&2?bottom:top;
            juce::Path trap;
            trap.addTriangle(x,y,x+(i&1?-45:45),y,x,y+(i&2?-45:45));
            g.setColour(edge);g.fillPath(trap);
            for(int j=0;j<6;++j){
                auto a=(j+1)*6.f;
                line(g,x+(i&1?-a:a),y,x,y+(i&2?-a:a),p.line,2);
            }
        }
        for(int i=0;i<3;i++)for(int j=0;j<2;j++){
            float x=128+82*i,y=j?bottom-13:top;
            rect(g,{x,y,72,13},edge,3);
            rect(g,{x+4,y+2,64,9},p.line,2);
            for(int k=0;k<8;++k)line(g,x+8+8*k,y+3,x+8+8*k,y+9,edge);
        }
        for(float x:{left,right-14})
            for(int j=0;j<18;++j)rect(g,{x,244.f+j*9,14,7},j%2?p.card:edge,1);
        const C reflection=p.accent.withAlpha(.18f+.82f*wet);
        wash(g,237,330,143,p.accent.withAlpha(.007f*extra[Studio::Ambience]));
        for(int j=0;j<3;++j){
            const auto ink=reflection.withMultipliedAlpha(1-.17f*j);
            float x=j==0?216:j==1?266:415,y=j==0?200:j==1?460:264;
            line(g,152,330,x,y,ink,2);line(g,x,y,301,335,ink,2);
            disc(g,x,y,5,ink);
        }
        line(g,151,330,301,335,p.text,2);
        for(int i=0;i<5;i++){
            const float r=28+19*i;
            juce::Path arc;
            arc.addCentredArc(152,330,r,r,0,.91f,2.23f,true);
            g.setColour(p.text.withAlpha(.49f-i*.073f));
            g.strokePath(arc,juce::PathStrokeType(2.f));
        }
        rect(g,{105,282,48,98},edge,5);
        for(int j=0;j<2;j++){
            disc(g,144,307+48*j,14,edge);
            line(g,151,290+48*j,151,324+48*j,p.accent,4);
        }
        rect(g,{121,314,8,34},p.line,2);
        for(int j=0;j<2;j++){
            float x=307+j*15,y=321+25*j;
            line(g,x,y,x+29,y,edge,15);line(g,x+8,y,x+29,y,p.sub,5);
            disc(g,x,y,11,edge);disc(g,x,y,7,j?p.text:p.accent);
        }
        g.setColour(p.line);g.drawRoundedRectangle({left,top,368,288},3,3);
        rect(g,{64,494,364,55},p.card,8);
        text(g,{80,494,205,55},uiText("FIRST REFLECTION","ПЕРВОЕ ОТРАЖЕНИЕ"),17,p.sub,true,J::centredLeft,.08f);
        text(g,{290,494,118,55},S(1+390*sizeValue/343,1)+uiText(" ms"," мс"),24,p.accent,true,J::centredRight);
    }
    void speaker(G& g)const{
        G::ScopedSaveState save(g);
        auto b=front();
        juce::Path stage;
        stage.addRoundedRectangle(b.expanded(6,0),10);
        g.reduceClipRegion(stage);
        g.setColour(juce::Colours::black);g.fillRect(b.expanded(6,0));
        g.drawImage(CabArt::image(chosenCab()),b);
        if(dual)return;
        for(int i=0;i<2;++i){
            const C col=i?micB:p.accent;
            auto tip=capsule(i);
            float pos=tip.x,top=tip.y;
            if(drag==i){
                line(g,pos,b.getY(),pos,b.getBottom(),col.withAlpha(.6f));
                line(g,b.getX(),top,b.getRight(),top,col.withAlpha(.6f));
            }
            const int type=int(extra[Studio::MicA+i]);
            const float w=type==0?14.f:type==1?19.f:21.f;
            const C dark(0xff090b0f);
            const C metal=type==2?C(0xffefce85):type==1?C(0xffcfcbc3):C(0xff787d82);
            juce::Path cable;
            cable.startNewSubPath(pos,top+95);
            cable.cubicTo(pos,top+162,pos+(i?43:-43),479,pos+(i?13:-13),550);
            g.setColour(dark);g.strokePath(cable,juce::PathStrokeType(9));
            g.setColour(C(0xff484848));g.strokePath(cable,juce::PathStrokeType(2));
            rect(g,{pos-w+1,top+11,2*w+5,110},C(0x78000000),9);
            auto tubePart=[&](float dx,float y,float h,C ink,float round){
                juce::ColourGradient grad(ink.darker(),pos-dx,top,dark,pos+dx,top,false);
                grad.addColour(.2,ink);grad.addColour(.45,ink.darker(.4f));grad.addColour(.91,ink.darker(2.f));
                g.setGradientFill(grad);g.fillRoundedRectangle(pos-dx,top+y,2*dx,h,round);
            };
            tubePart(8,92,27,C(0xff5d5c59),3);
            tubePart(type==3?12:w*.82f,15,88,C(0xff393c40),6);
            const float length=type==0?26.f:type==1?52.f:type==2?44.f:60.f;
            tubePart(w,16,length,metal,type==0?4.f:12.f);
            for(int j=0;j<(length-6)*.3f;++j)
                line(g,pos-w+3,top+21+3*j,pos+w-3,top+21+3*j,dark.withAlpha(.76f),1.6f);
            if(type==2||type==0)for(int j=-3;j<4;++j)
                line(g,pos+3*j,top+19,pos+3*j,top+11+length,dark.withAlpha(.6f));
            if(type==1)for(float k:{-14.f,0.f,14.f})
                line(g,pos+k,top+19,pos+k,top+65,metal,2);
            if(type==3)tubePart(w+1,14,55,C(0xff303135),16);
            rect(g,{pos-w*.88f,top+18+length,w*1.76f,4},col,2);
            rect(g,{pos-9,top+97,18,3},dark,2);
            disc(g,pos,top,23,dark);disc(g,pos,top,20,col);disc(g,pos,top,17,drag==i?col:dark);
            text(g,centred(pos,top,33,32),i?"2":"1",21,drag==i?dark:col,true,juce::Justification::centred);
        }
    }
public:
    std::function<bool()> fromChain;
    std::function<void()> openDual;
    bool loadIR(const juce::File& wav){
        auto s=proc.rig.setup();
        RigFile file;
        if(!AssetList::readFile(wav,file)){error=AssetList::unreadable();repaint();return false;}
        s.a=3;s.dual=false;s.singleIR=true;s.files[0]=std::move(file);
        if(!proc.configureRig(s)){error=proc.rig.status().error;repaint();return false;}
        error=AssetList::update(wav)?S():AssetList::unsaved();
        gallery=false;refresh(true);return true;
    }
    PowerView(Processor& processor,Bank& controls):proc(processor),bank(controls){
        setComponentID("powerView");setWantsKeyboardFocus(true);
        auto setup=[&](Key& key,S name,S id){
            key.setComponentID(id);key.setButtonText(name);addAndMakeVisible(key);
            key.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        };
        setup(tabs[0],"Power amp","powerPage");setup(tabs[1],"Cabinet","micPage");
        setup(tabs[2],"Room","roomPage");setup(tabs[3],"Iron","ironPage");
        setup(done,"Done","closePower");setup(reset,"Reset page","resetPower");
        setup(dualPage,"Dual / IR","dualPage");
        setup(cabSwitch,"","cabSwitch");setup(singleCab,"","singleCab");
        setup(previousCab,"","previousCab");setup(nextCab,"","nextCab");setup(chooseCab,"","chooseCab");
        previousCab.arrow=-1;nextCab.arrow=1;chooseCab.arrow=2;
        previousCab.onClick=[this]{select((chosenCab()+5)%6);};
        nextCab.onClick=[this]{select((chosenCab()+1)%6);};
        chooseCab.onClick=[this]{error.clear();gallery=true;populate();refresh(true);};
        setup(addIR,"+ IR","addIR");setup(forgetIR,"","forgetIR");
        addAndMakeVisible(userIR);userIR.setComponentID("userIR");
        addIR.onClick=[this]{
            wavPicker=std::make_unique<juce::FileChooser>(uiText("Choose cabinet impulse","Выбери импульс кабинета"),
                                                         juce::File(),"*.wav;*.wave");
            juce::Component::SafePointer<PowerView> safe(this);
            wavPicker->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
                [safe](const juce::FileChooser& f){if(safe&&f.getResult()!=juce::File{})safe->loadIR(f.getResult());});
        };
        userIR.onChange=[this]{
            int id=userIR.getSelectedId();
            forgetIR.setEnabled(id>=2);
            if(id==1){
                auto s=proc.rig.setup();s.dual=false;s.a=3;s.singleIR=true;
                if(proc.configureRig(s)){error.clear();gallery=false;}else error=proc.rig.status().error;
                refresh(true);
            }else if(juce::isPositiveAndBelow(id-2,paths.size())){
                // Keep the gallery open for shortcut management. A successful
                // load moves this WAV to the front of the local list.
                const auto path=paths[id-2];
                if(loadIR(juce::File(path))){
                    populate();
                    const int index=paths.indexOf(path);
                    if(index>=0){
                        userIR.setSelectedId(index+2,juce::dontSendNotification);
                        forgetIR.setEnabled(true);
                    }
                }
                gallery=true;refresh(true);
            }
        };
        forgetIR.onClick=[this]{
            int n=userIR.getSelectedId()-2;
            if(juce::isPositiveAndBelow(n,paths.size())&&AssetList::update(juce::File(paths[n]),true)){
                error.clear();populate();repaint();
            }
        };
        singleCab.onClick=[this]{returnToStock();refresh(true);};
        dualPage.onClick=[this]{if(openDual){setVisible(false);openDual();}};
        cabSwitch.onClick=[this]{proc.toggleBlock(Route::Cabinet);refresh(true);};
        done.primary=singleCab.primary=true;
        sliders[8].blend=true;
        for(int i=0;i<pageCount;++i)tabs[i].onClick=[this,i]{open(i);};
        done.onClick=[this]{if(gallery)open(1);else setVisible(false);};reset.onClick=[this]{restorePage();};
        for(int i=0;i<6;++i){
            setup(buttons[i],"","powerOption"+S(i));
            buttons[i].onClick=[this,i]{select(i);};
        }
        for(int i=0;i<8;++i){
            setup(models[i],StudioSettings::mics[i%4],"micType"+S(i));
            models[i].onClick=[this,i]{
                put(bank.studio.values[i/4],float(i%4));refresh(true);
            };
        }
        for(int i=0;i<stripCount+3;++i){
            auto& s=i<stripCount?sliders[i]:shared[i-stripCount];s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
            auto* v=i>=stripCount?proc.pars[sharedIDs[i-stripCount]]:i>8?bank.studio.values[Studio::Early+i-9]:
                    i==8?proc.pars[rift::mic]:bank.values[Bank::Sag+i];
            s.setTitle(v->getName(64));s.setComponentID(v->getParameterID());
            addAndMakeVisible(s);
            auto& attachment=i<stripCount?links[i]:sharedLinks[i-stripCount];
            attachment=std::make_unique<juce::SliderParameterAttachment>(*v,s);
            s.setDoubleClickReturnValue(true,v->convertFrom0to1(v->getDefaultValue()));
        }
        applyTheme(proc.palette());
    }
    ~PowerView()override{stopTimer();finishDrag();}
    void applyTheme(const Theme& theme){
        p=CabPalette::from(theme);
        done.pal=reset.pal=dualPage.pal=cabSwitch.pal=singleCab.pal=p;
        previousCab.pal=nextCab.pal=chooseCab.pal=addIR.pal=forgetIR.pal=p;
        userIR.setColour(juce::ComboBox::backgroundColourId,p.inset);
        userIR.setColour(juce::ComboBox::textColourId,p.text);
        userIR.setColour(juce::ComboBox::arrowColourId,p.accent);
        for(auto& slider:shared)slider.pal=p;
        for(auto& key:tabs)key.pal=p;
        for(auto& key:models)key.pal=p;
        for(auto& key:buttons)key.pal=p;
        for(auto& slider:sliders)slider.pal=p;
        sliders[5].pal.accent=sliders[7].pal.accent=micB;
        for(int i=4;i<8;i++)models[i].pal.accent=micB;
        repaint();
    }
    int currentTab()const{return page;}
    bool showingGallery()const{return gallery;}
    void showGallery(){chooseCab.onClick();}
    void open(int tab=0){
        finishDrag();page=tab>=0&&tab<pageCount?tab:0;
        gallery=false;error.clear();
        refresh(true);resized();setVisible(true);toFront(false);
        if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        if(isVisible())startTimerHz(20);else{stopTimer();finishDrag();}
    }
    void resized()override{
        tabs[0].setBounds(pixels({300,28,165,46}));tabs[3].setBounds(pixels({475,28,180,46}));
        tabs[1].setBounds(pixels({213,28,139,46}));dualPage.setBounds(pixels({358,28,139,46}));
        tabs[2].setBounds(pixels({503,28,139,46}));cabSwitch.setBounds(pixels({673,28,129,46}));
        done.setBounds(pixels({818,28,108,46}));reset.setBounds(pixels({780,608,146,42}));
        previousCab.setBounds(pixels({494,116,44,46}));chooseCab.setBounds(pixels({546,116,211,46}));
        userIR.setBounds(pixels({34,517,548,48}));forgetIR.setBounds(pixels({750,517,175,48}));
        addIR.setBounds(pixels(importBounds()));
        nextCab.setBounds(pixels({765,116,44,46}));singleCab.setBounds(pixels({494,394,431,50}));
        for(int i=0;i<6;++i)
            buttons[i].setBounds(pixels(page?Box(34+300.f*(i%3),108+199.f*(i/3),291,190):
                                             Box(494+i*109.5f,147,102,46)));
        for(int i=0;i<8;++i)
            models[i].setBounds(pixels({536+(i%4)*98.5f,184+(i/4)*118.f,94,37}));
        for(int i=0;i<4;++i){
            sliders[9+i].setBounds(pixels({494,196+i*82.f,431,32}));
            sliders[13+i].setBounds(pixels({494,219+i*99.f,431,37}));
            sliders[i].setBounds(pixels({494,287+i*82.f,431,36}));
            sliders[4+i].setBounds(pixels({494+(i/2)*221.f,251+(i%2)*118.f,209,36}));
        }
        sliders[8].setBounds(pixels({494,452,431,36}));
        for(int i=0;i<3;i++)
            shared[i].setBounds(pixels(page==2?Box(494,525,431,35):Box(34+304.f*i,542,283,35)));
    }
    void mouseMove(const juce::MouseEvent& e)override{
        setMouseCursor(hit(local(e))>=0?juce::MouseCursor::DraggingHandCursor:juce::MouseCursor::NormalCursor);
    }
    void mouseDown(const juce::MouseEvent& e)override{
        finishDrag();
        auto pt=local(e);drag=hit(pt);
        if(drag<0)return;
        grab=pt-capsule(drag);
        bank.values[Bank::DynPos+drag]->beginChangeGesture();
        bank.values[Bank::DynDist+drag]->beginChangeGesture();
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(drag<0)return;
        auto pt=local(e)-grab;
        auto cone=CabArt::cones[chosenCab()];
        auto norm=(pt-front().getPosition())/front().getWidth();
        float offset=(norm.x-(drag?cone.right:cone.left))*(drag?1.f:-1.f);
        auto* x=bank.values[Bank::DynPos+drag];auto* y=bank.values[Bank::DynDist+drag];
        x->setValueNotifyingHost(x->convertTo0to1(juce::jlimit(0.f,100.f,100*offset/cone.radius)));
        y->setValueNotifyingHost(y->convertTo0to1(juce::jlimit(2.f,40.f,2.f+(norm.y-cone.y+.09f)*200.f)));
        refresh(true);
    }
    void mouseUp(const juce::MouseEvent&)override{finishDrag();repaint();}
    bool keyPressed(const juce::KeyPress& key)override{
        if(key!=juce::KeyPress::escapeKey)return false;
        if(gallery)open(1);else setVisible(false);
        return true;
    }
    void paint(G& g)override{
        using J=juce::Justification;
        g.fillAll(C(0xd9070708));g.addTransform(juce::AffineTransform::scale(scale()).translated(origin()));
        rect(g,{0,0,width,height},p.panel,18);
        g.setColour(p.line);g.drawRoundedRectangle({1,1,width-2,height-2},17,2);
        text(g,{34,19,174,58},isCab()?uiText("CAB","КАБИНЕТ"):uiText("AMP","УСИЛИТЕЛЬ"),28,p.text,true,J::centredLeft,.045f);
        line(g,1,95,959,95,p.line);
        if(page!=1)rect(g,{32,114,428,455},p.inset,12);
        S hint;
        if(!page){
            text(g,{494,106,431,38},uiText("OUTPUT TUBES","ВЫХОДНЫЕ ЛАМПЫ"),18,p.accent,true,J::centredLeft,.1f);
            const int family=int(previous[Bank::Tube]);
            const char* info[]={"Original power section of the selected amp.","Earlier breakup and more upper mids.",
                                "Full low mids and softer presence.","Firm bass and increased clean headroom."};
            const char* ru[]={"Родной оконечник выбранного усилителя.","Ранний перегруз и больше верхней середины.",
                             "Плотный низ и мягкий верх.","Упругий бас и запас чистой громкости."};
            text(g,{494,199,430,36},uiText(info[family],ru[family]),19,p.sub,false);
            for(int i=0;i<4;++i){
                const float y=250+i*82.f;
                const char* hints[]={"Supply compression","Asymmetric clipping","Speaker low end","Pick attack"};
                text(g,{494,y,148,34},Bank::labels[Bank::Sag+i],23,p.text);
                const char* ruHints[]={"Просадка питания","Асимметрия перегруза","Резонанс низов","Атака медиатора"};
                text(g,{644,y+1,205,32},uiText(hints[i],ruHints[i]),17,p.sub,false);
                text(g,{850,y,76,34},S(previous[Bank::Sag+i],1),24,p.accent,true,J::centredRight);
            }
            for(int j=0;j<21;++j){
                rect(g,{58.f+18*j,139,10,37},p.card,5);
                rect(g,{60.f+18*j,141,7,33},C(0xff030304),4);
            }
            for(float x:{140.f,351.f})tube(g,x,436,p.accent,family,previous[Bank::Bias],previous[Bank::Sag]);
            text(g,{61,526,370,29},S(lastHead>=0&&lastHead<headCount?headNames[lastHead]:"RIFT").toUpperCase(),
                 19,p.text,true,J::centred,.15f);
            hint=uiText("Select Stock and reset both Power amp and Iron for the original circuit.",
                        "Для исходного звука выбери Stock и сбрось настройки оконечника и трансформатора.");
        }else if(gallery){
            hint=uiText("Select a cabinet or IR to use it now. Removing a shortcut keeps the WAV on disk.",
                        "Выбор сразу меняет звук. Если убрать IR из списка, WAV останется на диске.");
        }else if(page==1&&dual){
            speaker(g);
            text(g,{34,516,424,40},uiText("Single  /  ","Один кабинет  /  ")+CabArt::name(chosenCab()),20,p.sub,true,J::centred);
            text(g,{494,133,430,46},uiText("Dual selected","Выбрана пара"),28,p.accent);
            for(int i=0;i<2;++i){
                float y=190.f+i*43.f;
                text(g,{494,y,337,36},S(i+1)+"   "+pairNames[i],21,p.text);
                text(g,{836,y,89,36},S(i?lastBlend:100-lastBlend,1)+" %",20,p.accent,true,J::centredRight);
            }
            line(g,494,288,925,288,p.line);
            text(g,{494,301,430,36},uiText("One cabinet with movable microphones",
                                          "Один кабинет с настройкой микрофонов"),20,p.text);
            text(g,{494,340,430,32},uiText("The pair and its IRs stay saved.",
                                          "Настройки пары и импульсы сохранятся."),19,p.sub,false);
            hint=uiText("Open Dual to edit the pair or load a WAV.",
                        "Во вкладке «Пара» можно настроить оба кабинета и загрузить WAV.");
        }else if(page==1){
            if(singleIR){
                rect(g,{34,116,432,367},p.inset,12);
                text(g,{50,188,400,86},"IR",84,p.accent,true,J::centred);
                text(g,{50,274,400,42},irName,24,p.text,true,J::centred);
                text(g,{45,327,410,40},uiText("WAV  /  Saved in project","WAV  /  Сохранён в проекте"),18,p.sub,false,J::centred);
                text(g,{494,226,431,45},uiText("Single impulse","Один импульс"),28,p.accent);
                text(g,{494,280,431,37},uiText("Mic position is baked into the WAV.","Позиция микрофона уже записана в WAV."),20,p.text,false);
                text(g,{494,322,431,37},uiText("Open Dual to mix in another cabinet.","Во вкладке «Пара» можно добавить второй кабинет."),19,p.sub,false);
            }else{
                speaker(g);
                for(int i=0;i<2;++i){
                    float y=184+i*118.f;
                    line(g,494,y-10,925,y-10,p.line);
                    disc(g,510,y+18,16,i?micB:p.accent);
                    text(g,{494,y,32,36},i?"2":"1",19,p.inset,true,J::centred);
                    for(int j=0;j<2;++j){
                        float x=494+221.f*j;
                        text(g,{x,y+40,114,29},j?uiText("Distance","Расстояние"):uiText("Position","Позиция"),18,p.sub,false);
                        const auto value=previous[(j?Bank::DynDist:Bank::DynPos)+i];
                        text(g,{x+111,y+40,97,29},S(value,1)+(j?uiText(" cm"," см"):S(" %")),19,p.text,true,J::centredRight);
                    }
                }
                line(g,494,412,925,412,p.line);
                text(g,{494,421,196,32},uiText("Mic blend","Баланс микрофонов"),20,p.text);
                const int percent=juce::roundToInt(10*lastMix);
                text(g,{671,421,124,32},uiText("Mic 1   ","Мик. 1   ")+S(100-percent)+"%",19,p.accent,true,J::centredRight);
                text(g,{801,421,124,32},uiText("Mic 2   ","Мик. 2   ")+S(percent)+"%",19,micB,true,J::centredRight);
            }
            line(g,34,507,926,507,p.line);
            for(int i=0;i<3;i++){
                auto x=34+304.f*i;
                auto label=i==0?uiText("Low cut","Срез НЧ"):i==1?uiText("High cut","Срез ВЧ"):uiText("Classic reflections","Отражения Classic");
                auto value=i==2?S(sharedValues[i]*10,0)+"%":S(sharedValues[i],0)+uiText(" Hz"," Гц");
                text(g,{x,514,181,30},label,19,p.sub);
                text(g,{x+181,514,102,30},value,19,p.text,true,J::centredRight);
            }
            hint=singleIR?uiText("Click the IR name to choose another cabinet or WAV.","Нажми на имя IR, чтобы выбрать другой кабинет или WAV."):uiText("Click the cabinet name to change it. Drag mics sideways or down to move them away.",
                        "Нажми на имя кабинета для выбора. Тяни микрофон вбок к краю или вниз от динамика.");
        }else{
            const bool iron=page==3;
            if(iron)ironPanel(g);else roomPlan(g);
            text(g,{494,106,431,38},iron?uiText("VALVES AND TRANSFORMER","ЛАМПЫ И ТРАНСФОРМАТОР"):uiText("CABINET ROOM","АКУСТИКА КОМНАТЫ"),18,p.accent,true,J::centredLeft,.1f);
            static constexpr const char* hints[]={"Level of the first eight wall reflections",
                        "Distance between the side walls","Level of the diffuse tail","High-frequency absorption",
                        "Grid conduction and bias shift","Voltage loss under sustained load",
                        "Recharge time after a loud note","Low-frequency core saturation"};
            static constexpr const char* ruLabels[]={"Ранние отражения","Размер комнаты","Объём","Поглощение",
                "Ток сетки","Просадка питания","Восстановление","Трансформатор"};
            static constexpr const char* ruHints[]={"","","","","Ток сетки и сдвиг смещения","Падение напряжения под нагрузкой",
                "Время восстановления после громкой ноты","Насыщение сердечника на низких частотах"};
            for(int i=0;i<4;++i){
                const int index=(iron?Studio::Grid:Studio::Early)+i,n=index-Studio::Early;
                const float y=iron?154+i*99.f:154+i*82.f;
                text(g,{494,y,290,36},uiText(Studio::labels[index],ruLabels[n]),23,p.text);
                if(iron)text(g,{494,y+34,430,29},uiText(hints[n],ruHints[n]),18,p.sub,false);
                auto unit=index==Studio::Size?uiText("m","м"):index==Studio::Recovery?uiText("ms","мс"):S("%");
                text(g,{782,y,144,36},S(extra[index],index==Studio::Size?1:0)+" "+unit,23,p.accent,true,J::centredRight);
            }
            if(iron)hint=uiText("Recovery affects Supply drop. Reset restores the original output stage.",
                                 "Восстановление влияет на просадку питания. Сброс вернёт исходный звук.");
            else{
                text(g,{494,483,290,36},uiText("Classic reflections","Отражения Classic"),23,p.text);
                text(g,{782,483,144,36},S(sharedValues[2]*10,0)+" %",23,p.accent,true,J::centredRight);
                hint=uiText("The same room applies to single cabinets, IRs and pairs.",
                            "Общая комната для одиночного кабинета, импульса IR и пары.");
            }
        }
        if(isCab()&&error.isNotEmpty())hint=error;
        else if(globalOff)hint=uiText("RIFT is bypassed. Changes are saved.","RIFT отключён. Настройки сохранятся.");
        else if(disabled)hint=isCab()?uiText("Cab is off. Enable it above to hear changes.",
                                               "Кабинет отключён. Включи его вверху, чтобы услышать изменения."):
                                       uiText("Enable the amp in the chain to hear changes.",
                                              "Чтобы услышать изменения, включи усилитель в цепочке.");
        else if(laneMuted)hint=uiText("Only lane B is audible. Bring lane A into the mix.","Слышна только ветка B. Добавь ветку A в микс.");
        else if(!isCab()&&nam)hint=uiText("NAM is active. Select a native amp to hear these controls.",
                                          "Сейчас работает NAM. Выбери встроенный усилитель для этих настроек.");
        line(g,1,589,959,589,p.line);
        text(g,{34,605,reset.isVisible()?724.f:892.f,46},hint,19,error.isNotEmpty()?p.accent:p.sub,false);
    }
};
}
