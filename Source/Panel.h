#pragma once
#include "Practice.h"
#include "CalibrationView.h"
#include "LeadResponse.h"
#include "TunerView.h"
#include "Console.h"
#include "ChainView.h"
#include "RigView.h"
#include "LibraryView.h"
#include "SceneView.h"
#include "PedalView.h"
#include "PowerView.h"
#include "ParallelView.h"
#include "DrumView.h"
#include "ToolsView.h"
#include "StageView.h"
#include "MasterEqView.h"
#include "DiagnosticsView.h"
#include "GraphView.h"
namespace rift {
using Rect=juce::Rectangle<float>;
using Pt=juce::Point<float>;
class HeaderButton final : public juce::Button {
public:
    juce::Colour highlight{0xffffb563};
    void applyTheme(const Theme& theme){highlight=theme.accent;repaint();}
    explicit HeaderButton(const char* label):Button(label){
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void paintButton(juce::Graphics& g,bool hover,bool down)override{
        const auto bounds=getLocalBounds().toFloat().reduced(.75f);
        g.setColour(highlight.withAlpha(down?.3f:hover?.2f:.08f));
        g.fillRoundedRectangle(bounds,5.f);
        g.setColour(highlight.withAlpha(hover?1.f:.46f));
        g.drawRoundedRectangle(bounds,5.f,1.f);
        g.setColour(highlight);
        g.setFont(juce::FontOptions(getHeight()*.43f,juce::Font::bold));
        g.drawFittedText(getButtonText(),getLocalBounds(),juce::Justification::centred,1);
    }
};

class Panel final: public AudioProcessorEditor,private Timer {
    Processor& proc;
    PracticeBar bar;
    LibraryView library{proc};
    SceneView sceneView{proc};
    PedalView pedalView{proc.pedals};
    PowerView powerView{proc,proc.powerStage};
    ParallelView parallelView{proc};
    DrumView drumEditor{proc};
    ToolsView toolsView;
    StageView stage{proc};
    MasterEqView eqView{proc.masterEq};
    DiagnosticsView diagnostics{proc};
    GraphView graph{proc};
    TextButton toolsButton{"Tools"},masterButton{"Master EQ / Draw"};
    void selectSection(int page){
        if(page==3)eqView.open();
        else setTab(page);
    }
    void openTool(int which){
        switch(which){
            case 1: pedalView.open();break;
            case 2: powerView.open();break;
            case 3: powerView.open(1);break;
            case 4: if(proc.route().advanced)parallelView.open();break;
            case 5: drumEditor.open();break;
            case 6: library.open();break;
            case 8: sceneView.open();break;
            case 9: diagnostics.open();break;
            case 10: stage.open();break;
            case 11: graph.open();break;
            case 12: eqView.open();break;
            case 13: drumEditor.openSong();break;
            case 14: powerView.open(2);break;
            case 15: powerView.open(3);break;
            case 16: settings.openLibrary();break;
            case 7: URL("https://github.com/maximprokopchuk/RiftAmp/releases").launchInDefaultBrowser();break;
        }
    }
    void toolsMenu(){toolsView.open(proc.palette(),proc.route().advanced);}
    TextButton compareButton{"A / B"};
    void compareTone(){
        proc.compare();
        compareButton.setButtonText(proc.library.sideB?"B > A":"A > B");
        repaint();
    }
    RigView settings{proc};
    ChainView chain;
    TextButton simple{"Simple"},advanced{"Advanced"},routing{"Edit chain"},model{"Amp / NAM"},cabsButton{"Cab / IR"},quality{"Quality & pitch"};
    int statusRevision=-1,shownHead=-1;
    void updateRigBar(){
        compareButton.setButtonText(proc.library.sideB?"B > A":"A > B");
        const auto r=proc.route();
        simple.setToggleState(!r.advanced,dontSendNotification);
        advanced.setToggleState(r.advanced,dontSendNotification);
        routing.setEnabled(r.advanced);
        if(!r.advanced&&chain.isVisible())chain.setVisible(false);
        if(statusRevision!=proc.rig.revision.load()||shownHead!=proc.ampModel->getIndex()){
            if(shownHead!=proc.ampModel->getIndex())repaint();
            shownHead=proc.ampModel->getIndex();
            statusRevision=proc.rig.revision.load();
            const auto s=proc.rig.setup();
            const bool failed=proc.rig.status().error.isNotEmpty();
            chain.originMark=s.nam&&s.files[2].online?toneLogo(true):Image{};
            chain.repaint();
            model.setButtonText(s.nam&&s.files[2].online?"TONE3000":s.nam?(failed?"Check NAM":"NAM active"):
                                shownHead?headNames[shownHead]:"Amp / NAM");
            cabsButton.setButtonText(s.dual?(failed?"Check IR":"Dual cab / IR"):"Cab / IR");
        }
        settings.refresh();
    }
    void installRig(){
        for(auto* b:{&simple,&advanced,&routing,&model,&cabsButton,&quality,&compareButton,&toolsButton}){
            b->setComponentID(b->getButtonText());addAndMakeVisible(b);
        }
        addChildComponent(pedalView);addChildComponent(powerView);
        addChildComponent(sceneView);addChildComponent(toolsView);
        addChildComponent(stage);addChildComponent(eqView);
        addChildComponent(graph);addChildComponent(diagnostics);
        toolsView.chosen=[this](int which){openTool(which);};
        eqView.changed=[this]{proc.dirty();};
        graph.editExternal=[this](int page){if(page==3)eqView.open();else settings.open(page);};
        eqView.showGraphic=[this]{setTab(3);};
        addChildComponent(masterButton);
        masterButton.setComponentID("Open master EQ");
        masterButton.setTooltip("Parametric and dynamic EQ after both paths. Draw up to four curves.");
        masterButton.onClick=[this]{eqView.open();};
        addChildComponent(parallelView);addChildComponent(drumEditor);
        pedalView.changed=[this]{proc.dirty();};
        toolsButton.onClick=[this]{toolsMenu();};
        toolsButton.setTooltip("Pedals, power stage, mics, parallel amps, drums and presets");
        addChildComponent(chain);addChildComponent(settings);
        chain.setComponentID("chain");
        compareButton.setTooltip("A/B comparison. First press copies A to B. Edit B, then switch back.");
        compareButton.setButtonText(proc.library.sideB?"B > A":"A > B");
        compareButton.onClick=[this]{compareTone();};
        simple.onClick=[this]{auto r=proc.route();r.advanced=false;proc.changeRoute(r);updateRigBar();};
        advanced.onClick=[this]{auto r=proc.route();r.advanced=true;proc.changeRoute(r);updateRigBar();chain.open();};
        routing.onClick=[this]{chain.open();};
        model.onClick=[this]{settings.open(0);};
        cabsButton.onClick=[this]{settings.open(1);};
        quality.onClick=[this]{settings.open(2);};
        chain.readOrder=[this]{return proc.route().order;};
        chain.moveBlock=[this](int a,int b){auto r=proc.route();r.move(a,b);proc.changeRoute(r);};
        chain.active=[this](int i){return proc.enabledBlock(i);};
        chain.toggle=[this](int i){proc.toggleBlock(i);};
        chain.reset=[this]{auto r=proc.route();r.order=Route::standard;proc.changeRoute(r);};
        chain.edit=[this](int i){
            constexpr int pages[]={1,1,0,0,0,0,1,2,3,4,4,4};
            if(!isPositiveAndBelow(i,12))return;
            selectSection(pages[i]);
            if(i==Route::Amplifier&&proc.rig.setup().nam)settings.open(0);
            if(i==Route::Cabinet&&proc.rig.setup().dual)settings.open(1);
        };
        updateRigBar();
    }
    Console console{proc};
    HeaderButton calibrate{"CAL"};
    CalibrationView calibration;
    LeadResponse response{proc};
    TextButton responseButton{"RESPONSE"};
    HeaderButton tunerButton{"TUNE"};
    TunerView tunerView{proc.tuner};
    Image originalFace,face;
    class SkinButton final : public Button {
    public:
        SkinButton():Button("Choose visual theme"){
            setComponentID("theme");
            setMouseCursor(MouseCursor::PointingHandCursor);
            setWantsKeyboardFocus(true);
        }
        Colour accent;
        void paintButton(Graphics& g,bool over,bool pressed) override {
            const bool focus=over||pressed||hasKeyboardFocus(false);
            auto box=getLocalBounds().toFloat().reduced(1);
            g.setColour(focus?accent.withAlpha(.17f):Colours::black.withAlpha(.38f));
            g.fillRoundedRectangle(box,6);
            g.setColour(accent.withAlpha(focus?1.f:.35f));
            g.drawRoundedRectangle(box,6,1);
            // Three inset swatches arranged like the slant of the RIFT mark.
            float size=box.getHeight()*.50f;
            for(int i=0;i<3;i++){
                Path swatch;
                swatch.addRoundedRectangle(box.getCentreX()+size*(i-1)*.38f-size*.13f,
                                          box.getCentreY()-size*.5f,size*.26f,size,1.f);
                g.setColour(accent.withAlpha(.38f+.31f*i));
                g.fillPath(swatch,AffineTransform::shear(-.34f,0).translated(.34f*box.getCentreY(),0));
            }
        }
    } skinButton;
    TooltipWindow tooltips{this,550};
    int shownSkin=-1,style=0;
    Colour tinted(std::uint32_t argb)const{return proc.palette().tint(argb);}
    void skinMenu(){
        PopupMenu options;
        static_assert(Console::total==Processor::styleCount);
        options.addSectionHeader("Layout");
        for(int i=0;i<Console::total;i++)options.addItem(101+i,Console::names[i],true,i==style);
        options.addSeparator();
        options.addSectionHeader("Colour");
        for(int i=0;i<Theme::count;i++){
            const auto& t=Theme::get(i);
            Image swatch(Image::ARGB,28,28,true);
            Graphics brush(swatch);
            brush.setColour(t.accent);brush.fillEllipse(3.f,3.f,22.f,22.f);
            options.addItem(i+1,t.name,true,i==proc.skin.load(),swatch);
        }
        Component::SafePointer<Panel> safe(this);
        options.showMenuAsync(PopupMenu::Options().withTargetComponent(&skinButton)
                              .withMinimumWidth(166).withStandardItemHeight(32),
                              [safe](int id){if(!safe||!id)return;
            if(id>=101)safe->setStyle(id-101);
            else safe->setSkin(id-1);});
    }
    void refreshTheme(){
        const int index=proc.skin.load();
        if(index==shownSkin&&style==proc.displayStyle.load())return;
        style=proc.displayStyle.load();
        hot=-1;
        shownSkin=index;
        const auto& t=Theme::get(index);
        if(!style)face=t.artwork(originalFace);
        textCol=t.text;amber=t.accent;ink=t.background;dim=t.tint(0xffb7ab9b);
        skinButton.accent=t.accent;
        skinButton.setTitle("Layout and colour, "+String(Console::names[style])+" / "+String(t.name));
        skinButton.setTooltip(skinButton.getTitle());
        bar.applyTheme(t);graph.applyTheme(t);diagnostics.applyTheme(t);
        chain.applyTheme(t);settings.applyTheme(t);powerView.applyTheme(t);parallelView.applyTheme(t);
        for(auto* b:{&simple,&advanced,&routing,&model,&cabsButton,&quality,&compareButton,&toolsButton}){
            b->setColour(TextButton::buttonColourId,t.tint(0xff262423));
            b->setColour(TextButton::buttonOnColourId,t.accent);
            b->setColour(TextButton::textColourOffId,t.text);
            b->setColour(TextButton::textColourOnId,Colours::black);
        }
        masterButton.setColour(TextButton::buttonColourId,t.tint(0xff262423));
        masterButton.setColour(TextButton::textColourOffId,t.accent);
        calibrate.applyTheme(t);
        responseButton.setColour(TextButton::buttonColourId,t.tint(0xff262423));
        responseButton.setColour(TextButton::textColourOffId,t.accent);
        calibration.applyTheme(t);response.applyTheme(t);
        tunerButton.applyTheme(t);tunerView.applyTheme(t);
        if(style)console.arrange(style,tab);
        resized();
        repaint();
    }
    int tab=1,hot=-1,drag=-1;
    float startNorm=0,displayLevel[2]{};
    Values shown{};
    int previousProgram=-1;
    struct Control {int id;float x,y,r;const char* title;};
    std::vector<Control> dials;
    struct Switch {int id; Rect box;const char* name;};
    std::vector<Switch> switches;
    Colour textCol,amber,ink,dim;
    static constexpr int tabs[]={0,341,647,950,1236,1536};
    static constexpr float dx[]={216,402,586,770,955,1139,1325};
    static constexpr float dy[]={628,628,628,628,628,628,628};
    static constexpr float angle[]={.814f,-.652f,.50f,-.785f,.57f,-.321f,1.10f};
    static constexpr float fx[]={105,471,833,1234};
    static constexpr float fa[]={0.f,-1.06f,0.f,.485f};
    float scale()const{return float(getWidth())/1536.f;}
    Pt loc(const MouseEvent& e)const{return e.position/scale();}
    float val(int i)const{return proc.read(i);}
    bool on(int i)const{return val(i)>.5f;}
    static Rect center(float x,float y,float w,float h){return {x-w/2,y-h/2,w,h};}
    void label(Graphics& g,Rect b,const String& s,float h,Colour col,bool heavy=true,float kerning=.045f){
        g.setColour(col);
        Font f(FontOptions(h,heavy?Font::bold:Font::plain));
        g.setFont(f.withExtraKerningFactor(kerning));
        g.drawText(s,b,Justification::centred,true);
    }
    void plate(Graphics& g,Rect b,float r=14.f){
        g.setColour(Colours::black.withAlpha(.5f));g.fillRoundedRectangle(b.translated(0,6),r);
        g.setGradientFill(ColourGradient(tinted(0xff393634),0,b.getY(),tinted(0xff151414),0,b.getBottom(),false));
        g.fillRoundedRectangle(b,r);g.setColour(tinted(0xff514942));g.drawRoundedRectangle(b,r,1.6f);
    }
    void light(Graphics& g,float x,float y,bool lit,float radius=7){
        g.setColour(tinted(0xff060606));g.fillEllipse(center(x,y,radius*2+5,radius*2+5));
        if(lit){
            g.setGradientFill(ColourGradient(tinted(0xfffe7e0e),x,y,tinted(0x00ff4b01),x+radius*3,y,true));
            g.fillEllipse(center(x,y,radius*6,radius*6));
        }
        g.setColour(lit?tinted(0xffffd477):tinted(0xff503d2f));g.fillEllipse(center(x,y,2*radius,2*radius));
    }
    String reading(int id)const{
        auto& s=spec[id];
        if(id==gate&&val(id)<=-90)return "OFF";
        return String(val(id),s.step>=1?0:(id==phaseSpeed||id==chorusRate)?2:1)+(s.unit[0]?" ":"")+s.unit;
    }
    void layoutControls(){
        switches.clear();dials.clear();
        for(int j=0;j<4;j++)dials.push_back({j,fx[j],964,37,""});
        if(tab==1){for(int j=0;j<7;j++)dials.push_back({gain+j,dx[j],dy[j],59,""});}
        if(tab==0 || tab==4){
            const int n=tab==0?4:3;
            const int foot[]={oct,fuzz,boost,phaser,chorus,delay,reverb};
            const char* names[]={"OCTAVE","FUZZ","OVERDRIVE","PHASER","CHORUS","DELAY","REVERB"};
            const int rows[][3]={{octaveMix,-1,-1},{fuzzAmount,fuzzTone,-1},{drive,tone,level},{phaseSpeed,phaseMix,-1},
                                 {chorusRate,chorusMix,-1},{timeMs,feedback,delayMix},{decay,damp,verbMix}};
            const char* labels[][3]={{"BLEND","",""},{"GAIN","TONE",""},{"DRIVE","TONE","LEVEL"},{"RATE","MIX",""},
                                     {"RATE","MIX",""},{"TIME","FEEDBACK","MIX"},{"DECAY","DAMP","MIX"}};
            for(int j=0;j<n;j++){
                float cx=52+(j+.5f)*1432/n;int m=j+(tab==0?0:4);
                switches.push_back({foot[m],center(cx,750,250,146),names[m]});
                for(int k=0;k<3 && rows[m][k]!=-1;++k){
                    bool single=rows[m][1]==-1;
                    float x=single||k==2?cx:cx+(k==0?-1:1)*(n==4?78:109);
                    float y=single?492:(k==2?565:rows[m][2]==-1?495:380);
                    dials.push_back({rows[m][k],x,y,single?74.f:49.f,labels[m][k]});
                }
            }
        }
        if(tab==2){
            switches.push_back({cabinet,center(1075,300,330,68),"CABINET"});
            dials.push_back({mic,950,467,64,"MIC B BLEND"});dials.push_back({space,1270,467,64,"ROOM"});
            dials.push_back({lowCut,950,700,64,"LOW CUT"});dials.push_back({highCut,1270,700,64,"HIGH CUT"});
        }
        if(tab==3){
            switches.push_back({eq,center(768,267,400,66),"GRAPHIC EQ"});
            for(int k=0;k<9;k++)dials.push_back({band0+k,180.f+147*k,550,48,spec[band0+k].name});
        }
    }
    void rotate(Graphics& g,const Control& c,float original,float rad){
        const float delta=(proc.pars[c.id]->getValue()-.5f)*4.7f-original;
        Graphics::ScopedSaveState save(g);Path mask;mask.addEllipse(center(c.x,c.y,rad*2,rad*2));
        g.reduceClipRegion(mask);
        g.drawImageTransformed(face,AffineTransform::rotation(delta,c.x,c.y));
    }
    void dial(Graphics& g,const Control& c){
        const float x=c.x,y=c.y,r=c.r;
        if(c.id<=output){
            rotate(g,c,fa[c.id],29.4f);
            const float readX[]={290,659,1069,1437};
            Rect b=center(readX[c.id],961,142,54);
            if(c.id==transpose)b=center(1072,961,112,54);
            if(c.id==output)b=center(1442,961,138,54);
            if(c.id==gate)b=center(658,961,146,54);
            if(c.id==input)b=center(296,961,135,54);
            g.setColour(tinted(0xff191817));g.fillRoundedRectangle(b,6);
            label(g,b,reading(c.id),25,hot==c.id?amber:textCol,false,.015f);return;
        }
        if(c.id>=gain&&c.id<=master){
            if(console.art.custom())console.art.knob(g,x,y,55,(proc.pars[c.id]->getValue()-.5f)*4.7f);
            else rotate(g,c,angle[c.id-gain],54);
        }
        else if(c.id>=band0&&c.id<=band8){
            const float v=y-val(c.id)*17;
            g.setColour(Colours::black);g.fillRoundedRectangle(x-7,338,14,424,6);
            g.setColour(amber);g.fillRect(x-2,jmin(y,v),4.f,std::abs(v-y));
            plate(g,center(x,v,87,46),6);g.setColour(hot==c.id?textCol:amber);g.fillRect(center(x,v,77,4));
            label(g,center(x,810,144,36),c.title,26,textCol);
            label(g,center(x,851,144,31),reading(c.id),22,hot==c.id?amber:dim,false);return;
        }else{
            float k=proc.pars[c.id]->getValue();
            for(int a=0;a<15;a++){
                float t=-2.35f+4.7f*a/14.f;
                g.setColour(a<=k*14?amber:tinted(0xff6a6259));
                g.drawLine(x+(r+4)*std::sin(t),y-(r+4)*std::cos(t),x+(r+13)*std::sin(t),y-(r+13)*std::cos(t),3);
            }
            Graphics::ScopedSaveState save(g);
            Path clip;clip.addEllipse(center(x,y,r*2,r*2));g.reduceClipRegion(clip);
            g.drawImageTransformed(face,AffineTransform::translation(-216,-628).scaled(r/57).rotated((k-.5f)*4.7f-angle[0]).translated(x,y));
        }
        if(c.title[0])label(g,center(x,y+r+30,260,32),c.title,22,textCol);
        if(hot==c.id||drag==c.id){
            Rect b=center(x,y-r-43,158,46);
            g.setColour(ink);g.fillRoundedRectangle(b,8);g.setColour(amber);g.drawRoundedRectangle(b,8,1.5f);
            label(g,b,reading(c.id),24,textCol);
        }
    }
    void controls(Graphics& g){
        if(tab==1){
            if(console.art.custom())console.art.plate(g,dx);
            auto select=center(768,847,618,43);
            g.setColour(tinted(0xff100f0e));g.fillRoundedRectangle(select,21);
            for(int i=0;i<3;i++){
                float cx=559+i*209.f;
                if(i==int(val(channel)))light(g,cx-74,847,true,6);
                label(g,center(cx,847,182,40),String(channels[i]).toUpperCase(),27,i==int(val(channel))?amber:textCol);
                if(i) {g.setColour(dim);g.fillRect(cx-105,836.f,2.f,22.f);}
            }
        }else{
            g.setGradientFill(ColourGradient(tinted(0xff302a26),768,450,tinted(0xff0a0909),100,890,true));
            g.fillRect(0,168,1536,738);
            if(tab==0||tab==4){
                for(auto& sw:switches){
                    const float x=sw.box.getCentreX();
                    Rect b=center(x,538,1432.f/switches.size()-22,628);
                    plate(g,b,27);
                    g.setColour(tinted(0xff0e0e0e));g.fillRoundedRectangle(b.reduced(12).withHeight(68),17);
                    label(g,center(x,269,300,55),sw.name,29,on(sw.id)?textCol:dim);
                    g.setColour(on(sw.id)?amber:tinted(0xff68584a));g.fillRect(center(x,307,115,3));
                    light(g,x,700,on(sw.id),9);
                    g.setGradientFill(ColourGradient(tinted(0xffbdb3a8),x,730,tinted(0xff423f3b),x,822,false));
                    g.fillEllipse(center(x,777,88,88));g.setColour(ink);g.fillEllipse(center(x,777,70,70));
                    g.setGradientFill(ColourGradient(tinted(0xfffaf0df),x,740,tinted(0xff746c64),x,810,false));
                    g.fillEllipse(center(x,777,61,61));
                    g.setColour(tinted(0xff655c54));g.drawEllipse(center(x,777,48,48),2);
                }
            }else{
                plate(g,{70,214,1396,650},20);
                const auto& sw=switches[0];plate(g,sw.box,12);
                light(g,sw.box.getX()+40,sw.box.getCentreY(),on(sw.id),8);
                label(g,sw.box,sw.name,27,on(sw.id)?amber:textCol);
                if(tab==3){
                    for(int j=-4;j<=4;j++){
                        float y=550.f-j*51.f;
                        g.setColour(j==0?tinted(0xffb28660):tinted(0xff4e4945));g.drawLine(130,y,1406,y,1);
                        label(g,center(103,y,52,36),String(j*3),18,dim);
                    }
                }else drawCab(g);
            }
        }
        for(const auto& d:dials)dial(g,d);
    }
    void drawCab(Graphics& g){
        const int cab=int(val(cabType));
        Rect box(125,261,615,490);plate(g,box,22);
        g.setColour(tinted(0xff100f0f));g.fillRoundedRectangle(box.reduced(16),12);
        for(int j=0;j<(cab==2?2:4);j++){
            float x=432+(j%2?135:-135),y=cab==2?507.f:506+(j<2?-112:112);
            float r=cab==2?122:102;
            g.setGradientFill(ColourGradient(tinted(0xff090909),x,y,tinted(cab==1?0xff594939:0xff3d3b39),x+r,y,true));
            g.fillEllipse(center(x,y,2*r,2*r));
            for(int n=0;n<6;n++){
                g.setColour(tinted(0xff171513));g.drawEllipse(center(x,y,2*(r-5*n),2*(r-5*n)),3);
            }
            g.setColour(ink);g.fillEllipse(center(x,y,77,77));
        }
        g.setColour(tinted(0x88000000));
        for(int j=0;j<82;j++)g.drawLine(146,282+j*5.5f,720,282+j*5.5f,2);
        for(int j=0;j<104;j++)g.drawLine(149+j*5.5f,282,149+j*5.5f,730,2);
        g.drawImage(face,348,287,166,43,529,304,475,109);
        label(g,center(431,807,490,49),String(cabs[cab]).toUpperCase(),31,textCol);
        label(g,center(159,807,62,52),"<",39,amber);label(g,center(706,807,62,52),">",39,amber);
    }
    void meter(Graphics& g){
        for(int c=0;c<2;c++){
            float y=c==0?33.f:58.f;
            g.setColour(tinted(0xff090a08));g.fillRect(1177.f,y-10,242.f,20.f);
            for(int k=0;k<17;k++){
                bool lit=displayLevel[c]>-57+k*3.5f;
                Colour col=k>15?Colour(0xffff7042):k>=13?Colour(0xffe6c459):(shownSkin==0?Colour(0xff9fdf48):amber);
                g.setColour(lit?col:tinted(0xff292923));g.fillRect(1181.f+k*14.f,y-5,11.f,10.f);
            }
        }
    }
    void timerCallback()override{
        if(proc.drums.songFinished()&&proc.drumPlay->get())*proc.drumPlay=false;
        refreshTheme();bar.animate();updateRigBar();
        bool refresh=false,moved=false;
        for(int i=0;i<rift::count;i++)if(shown[i]!=val(i)){shown[i]=val(i);refresh=true;}
        if(proc.getCurrentProgram()!=previousProgram){refresh=true;previousProgram=proc.getCurrentProgram();}
        for(int c=0;c<2;c++){
            float newLevel=jmax(displayLevel[c]-2,Decibels::gainToDecibels(proc.peaks[c].exchange(0.f),-70.f));
            moved|=displayLevel[c]!=newLevel;displayLevel[c]=newLevel;
        }
        if(refresh){repaint();if(response.isVisible())response.refresh();}
        else if(moved)repaint(((style?console.meters():Rect(1172,16,254,64))*scale()).getSmallestIntegerContainer());
    }
    int hit(Pt p)const{
        if(style)return console.hit(p);
        for(auto& d:dials){
            if(d.id>=band0&&d.id<=band8){if(center(d.x,d.y,112,460).contains(p))return d.id;}
            else if(p.getDistanceFrom(Pt(d.x,d.y))<d.r+20)return d.id;
        }
        return -1;
    }
    void change(int id,float value){
        auto* par=proc.pars[id];par->beginChangeGesture();proc.write(id,value,true);par->endChangeGesture();repaint();
    }
    void load(int i){proc.applyPreset((i+numPresets)%numPresets,true);repaint();}
    void menu(){library.open();}
public:
    explicit Panel(Processor& p,const std::atomic<bool>* monitor=nullptr):AudioProcessorEditor(p),proc(p),bar(p),calibration(p,monitor){
        addAndMakeVisible(bar);installRig();
        calibrate.setComponentID("cal");
        calibrate.setTitle("Calibrate guitar input");
        calibrate.onClick=[this]{calibration.open();};
        addAndMakeVisible(calibrate);
        addChildComponent(calibration);
        responseButton.setTitle("Adjust Lead response");
        responseButton.onClick=[this]{response.open();};
        addAndMakeVisible(responseButton);
        addChildComponent(response);
        tunerButton.setComponentID("tune");tunerButton.setTitle("Open chromatic tuner");
        addAndMakeVisible(tunerButton);addChildComponent(tunerView);
        tunerButton.onClick=[this]{tunerView.show();};
        addAndMakeVisible(skinButton);addChildComponent(library);
        skinButton.onClick=[this]{skinMenu();};
        originalFace=ImageCache::getFromMemory(riftArtBegin,int(reinterpret_cast<uintptr_t>(riftArtEnd)-reinterpret_cast<uintptr_t>(riftArtBegin)));
        refreshTheme();
        layoutControls();
        setOpaque(true);setResizable(true,false);setResizeLimits(720,559,1536,1192);
        if(auto* con=getConstrainer())con->setFixedAspectRatio(1536./1192.);
        setSize(990,768);displayLevel[0]=displayLevel[1]=-70;
        startTimerHz(30);
    }
    void resized()override{
        int top=roundToInt(getWidth()*2./3.);
        int split=roundToInt(1120*scale());
        bar.setBounds(0,top,getWidth(),jmax(0,split-top));
        int left=13;
        for(auto* b:{&simple,&advanced,&routing,&model,&cabsButton,&quality,&compareButton,&toolsButton}){
            int width=b==&simple?128:b==&advanced?188:b==&routing?184:b==&quality?235:b==&compareButton?136:b==&toolsButton?150:b==&model?215:204;
            b->setBounds((Rect(float(left),1130,float(width),51)*scale()).toNearestInt());
            left+=width+10;
        }
        library.setBounds(getLocalBounds());
        sceneView.setBounds(getLocalBounds());toolsView.setBounds(getLocalBounds());
        stage.setBounds(getLocalBounds());eqView.setBounds(getLocalBounds());
        graph.setBounds(getLocalBounds());diagnostics.setBounds(getLocalBounds());
        pedalView.setBounds(getLocalBounds());powerView.setBounds(getLocalBounds());
        parallelView.setBounds(getLocalBounds());drumEditor.setBounds(getLocalBounds());
        chain.setBounds(getLocalBounds());settings.setBounds(getLocalBounds());
        const Rect eqLink=style==1?Rect(1000,201,371,80):style==2?Rect(1030,174,352,76):Rect(1034,230,349,72);
        masterButton.setBounds((eqLink*scale()).toNearestInt());
        calibrate.setBounds((Rect(330,23,55,48)*scale()).toNearestInt());
        calibration.setBounds(getLocalBounds());
        responseButton.setBounds(((style?console.responseArea():Rect(1140,821,206,51))*scale()).toNearestInt());
        response.setBounds(getLocalBounds());
        tunerButton.setBounds((Rect(389,23,71,48)*scale()).toNearestInt());
        tunerView.setBounds(getLocalBounds());
        skinButton.setBounds((Rect(1074,20,65,52)*scale()).toNearestInt());
    }
    void songFromController(int delta){stage.step(delta);}
    void compareFromController(){compareTone();}
    void setStyle(int index){proc.chooseStyle(index);refreshTheme();}
    void setSkin(int index){proc.chooseSkin(index);refreshTheme();}
    ~Panel()override{stopTimer();if(drag>=0)proc.pars[drag]->endChangeGesture();}
    void paint(Graphics& g)override{
        g.fillAll(ink);g.addTransform(AffineTransform::scale(scale()));
        g.setImageResamplingQuality(Graphics::mediumResamplingQuality);
        if(tab==1)console.art.select(Head(proc.ampModel->getIndex()),shownSkin);
        if(style){console.paint(g,hot,displayLevel);return;}
        g.drawImageAt(face,0,0);
        const auto area=g.getClipBounds();
        if(area.getY()<94){
            meter(g);
            auto display=center(768,47,471,50);
            g.setColour(tinted(0xff0e0d0c));g.fillRoundedRectangle(display,8);
            int i=proc.getCurrentProgram();
            label(g,display,(proc.library.custom?String("U"):String(i+1).paddedLeft('0',2))+"   "+proc.patchName().toUpperCase(),30,textCol,false,.06f);
            if(!on(power)){
                g.setColour(tinted(0xdd161514));g.fillRect(1446,2,86,89);
                label(g,center(1489,46,87,54),"OFF",21,dim);
            }
        }
        if(area.getBottom()<=94)return;
        if(tab!=1){
            g.setColour(tinted(0xff1a1715));g.fillRect(342,151,304,17);
            float x=(tabs[tab]+tabs[tab+1])*.5f;
            for(int i=9;i>=1;i--){
                g.setColour(amber.withAlpha(.12f));g.fillRoundedRectangle(center(x,163,246.f+i*2,i*1.6f),3);
            }
            g.setColour(amber);g.fillRoundedRectangle(center(x,163,247,4),2);
        }
        controls(g);
    }
    void setTab(int t){tab=t;masterButton.setVisible(tab==3);responseButton.setVisible(tab==1);layoutControls();if(style)console.arrange(style,tab);hot=-1;repaint();}
    void mouseMove(const MouseEvent& e)override{
        int h=hit(loc(e));
        if(hot!=h){hot=h;repaint();}
        setMouseCursor(h<0?MouseCursor::NormalCursor:style==2&&h<=output?
                       MouseCursor::LeftRightResizeCursor:MouseCursor::UpDownResizeCursor);
    }
    void mouseExit(const MouseEvent&)override{hot=-1;repaint();}
    void mouseDown(const MouseEvent& e)override{
        auto p=loc(e);
        if(p.y<94){
            if(p.x>1441)change(power,!on(power));
            else if(p.x>469&&p.x<1067){
                if(p.x<553)load(proc.getCurrentProgram()-1);
                else if(p.x>980)load(proc.getCurrentProgram()+1);
                else menu();
            }
            return;
        }
        if(style){
            if(auto page=console.tabAt(p);page>=0){selectSection(page);return;}
            if(auto option=console.optionAt(p);option>=0){change(tab==1?channel:cabType,option);return;}
            if(auto sw=console.switchAt(p);sw>=0){change(sw,!on(sw));return;}
        }else{
            if(p.y<168){for(int i=0;i<5;i++)if(p.x<tabs[i+1]){selectSection(i);break;}return;}
            if(tab==1&&center(768,847,633,63).contains(p)){change(channel,int((p.x-452)/211));return;}
            if(tab==2&&center(432,800,620,85).contains(p)){change(cabType,(int(val(cabType))+(p.x<267?2:1))%3);return;}
            for(const auto& sw:switches)if(sw.box.contains(p)){change(sw.id,!on(sw.id));return;}
        }
        int id=hit(p);
        if(id<0)return;
        if(e.getNumberOfClicks()>1||e.mods.isRightButtonDown()){change(id,preset(0)[id]);return;}
        hot=drag=id;auto* par=proc.pars[id];par->beginChangeGesture();
        if(style&&console.fader(id))par->setValueNotifyingHost(console.faderValue(p.y));
        else if(!style&&id>=band0&&id<=band8)proc.write(id,jlimit(-12.f,12.f,(550-p.y)/17),true);
        startNorm=par->getValue();repaint();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(drag<0)return;
        float range=style?console.travel(drag):(drag>=band0&&drag<=band8?408.f:226.f);
        const int distance=style==2&&drag<=output?e.getDistanceFromDragStartX():-e.getDistanceFromDragStartY();
        float delta=distance/(range*scale())*(e.mods.isShiftDown()?.16f:1.f);
        proc.pars[drag]->setValueNotifyingHost(jlimit(0.f,1.f,startNorm+delta));repaint();
    }
    void mouseUp(const MouseEvent& e)override{
        if(drag>=0)proc.pars[drag]->endChangeGesture();
        drag=-1;hot=hit(loc(e));repaint();
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        int id=hit(loc(e));if(id<0||w.deltaY==0)return;
        auto& s=spec[id];float inc=jmax(s.step,(s.hi-s.lo)*(e.mods.isShiftDown()?.002f:.012f));
        change(id,jlimit(s.lo,s.hi,val(id)+(w.deltaY>0?inc:-inc)));
    }
};
inline AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
}
