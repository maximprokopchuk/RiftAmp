#pragma once
#include "Practice.h"
#include "CalibrationView.h"
#include "LeadResponse.h"
#include "TunerView.h"
#include "Console.h"
#include "RigView.h"
#include "ToneDeck.h"
#include "LibraryView.h"
#include "SceneView.h"
#include "PedalView.h"
#include "PowerView.h"
#include "DrumView.h"
#include "StageView.h"
#include "MasterEqView.h"
#include "DiagnosticsView.h"
#include "GraphView.h"
#include "Navigation.h"
namespace rift {
using Rect=juce::Rectangle<float>;
using Pt=juce::Point<float>;
class Panel final: public AudioProcessorEditor,private Timer {
    Processor& proc;
    PracticeBar bar;
    TextButton restorePower;
    bool lastPower=false,lastPowerRU=false;
    LibraryView library{proc};
    SceneView sceneView{proc};
    PedalView pedalView{proc.pedals};
    PowerView powerView{proc,proc.powerStage};
    DrumView drumEditor{proc};
    StageView stage{proc};
    MasterEqView eqView{proc.masterEq};
    DiagnosticsView diagnostics{proc};
    GraphView graph{proc};
    RigView settings{proc};
    ToneDeck toneDeck{proc};
    ParallelState strip;
    NavKey previous{"Previous preset",NavKey::Arrow},presetsMenu{"Presets",NavKey::Choice},next{"Next preset",NavKey::Arrow};
    NavKey saveTone{"Save preset",NavKey::Link},undoTone{"Undo",NavKey::History},redoTone{"Redo",NavKey::History};
    NavKey language{"Language"},skinButton{"theme",NavKey::Gear},bypass{"Power",NavKey::Power},calibrate{"cal"},tunerButton{"tune"};
    NavKey routing{"Full chain",NavKey::Map};
    NavKey model{"Amp / NAM",NavKey::Choice},responseButton{"Response",NavKey::Link},powerButton{"Power amp",NavKey::Link};
    NavKey classic{"Classic",NavKey::Mode},voice{"Modern Lead",NavKey::Mode},strike{"Strike",NavKey::Switch};
    NavKey ampSwitch{"Amp bypass",NavKey::Switch};
    NavKey masterButton{"Open master EQ",NavKey::Link},catalog{"Catalog",NavKey::Link},board{"Board",NavKey::Link};
    NavKey drums{"Drums",NavKey::Link},scenes{"Scenes",NavKey::Link};
    NavKey section[5],pedal[7];
    static constexpr int effectIds[]={2,4,5,3,9,10,11};
    static constexpr int sectionIds[]={5,6,7,8,10};
    static constexpr int pages[]={1,1,0,0,0,0,1,2,3,4,4,4};
    std::vector<NavKey*> keys;
    int statusRevision=-1,shownHead=-1,litBlocks=-1,secondLane=-1;
    bool russian=false,modelIsNam=false;
    // The amp and graphic EQ occupy the main panel. Other editors are
    // overlays, so they can simply leave the chain underneath them.
    // A docked editor leaves both the preset controls and section row usable.
    // The same component can also appear above the full-screen chain.
    int chainOrigin=-1,chainReturn=-1,highlight=-1,boardRevision=-1;
    int returnCab=1;
    bool returnGallery=false;
    Rectangle<int> pageBounds()const{return getLocalBounds().withTrimmedTop(roundToInt(168*scale()));}
    int docked()const{
        if(eqView.isVisible()&&eqView.getY()>0)return 3;
        if(settings.isVisible()&&settings.getY()>0)return 5; // dual cab
        if(powerView.isVisible()&&powerView.getY()>0)return 2;
        return -1;
    }
    void leavePage(){
        for(Component* c:std::array<Component*,3>{&powerView,&settings,&eqView})
            if(c->getY()>0){c->setVisible(false);c->setBounds(getLocalBounds());}
    }
    void showEq(){
        eqView.setBounds(graph.isVisible()||chainOrigin>=0?getLocalBounds():pageBounds());
        eqView.open();arrangeNavigation();
    }
    void showCab(int page,bool dock){
        powerView.setBounds(dock?pageBounds():getLocalBounds());powerView.open(page);arrangeNavigation();
    }
    void showDual(bool dock){
        settings.setBounds(dock?pageBounds():getLocalBounds());settings.open(1);arrangeNavigation();
    }
    void showPicker(){
        settings.setBounds(getLocalBounds());settings.open(0);
    }
    void showQuality(){
        leavePage();settings.open(2);arrangeNavigation();
    }
    void openFullTab(int page){
        if(graph.isVisible()){
            chainOrigin=tab;
            graph.setVisible(false);
        }
        setTab(page);
        if(chainOrigin>=0&&isShowing())routing.grabKeyboardFocus();
    }
    void backToChain(){
        if(chainOrigin>=0){
            const int origin=chainOrigin;
            chainOrigin=-1;
            setTab(origin);
        }
        else {
            chainReturn=docked();
            returnCab=powerView.currentTab();
            returnGallery=powerView.showingGallery();
            leavePage();
        }
        graph.open();
    }
    void selectSection(int page){
        const int active=docked();
        if(active==page||(active==5&&page==2))return;
        leavePage();
        if(page==3)showEq();
        else if(page==2)showCab(1,true);
        else setTab(page);
    }
    void editBlock(int id){
        if(id==15){pedalView.openCatalog(false);return;}
        if(id==12||id==13){pedalView.openSection(id==13);return;}
        if(id==14){showEq();return;}
        if(!isPositiveAndBelow(id,12))return;
        if(id==Route::Cabinet){showCab(1,false);return;}
        if(id==Route::Equalizer||id==Route::Amplifier){
            openFullTab(pages[id]);
            if(id==Route::Amplifier&&modelIsNam&&!toneDeck.hasCapture())showPicker();
            return;
        }
        if(!graph.isVisible())setTab(pages[id]);
        pedalView.openEffect(id);
    }
    // Keep an edit per gesture, scoped to this editor and the current tone.
    // Replaying a whole patch here would overwrite unrelated DAW automation.
    struct Edit { RangedAudioParameter* parameter;float before,after; };
    std::vector<Edit> past,future;
    unsigned historyGeneration=0,dragGeneration=0;
    float beforeDrag=0;
    void refreshHistory(){
        const auto generation=proc.library.generation.load();
        if(generation!=historyGeneration){
            past.clear();future.clear();historyGeneration=generation;
        }
        auto valid=[](const std::vector<Edit>& stack,bool redo){
            if(stack.empty())return false;
            const auto& edit=stack.back();
            return edit.parameter->getValue()==(redo?edit.before:edit.after);
        };
        undoTone.setEnabled(drag<0&&valid(past,false));
        redoTone.setEnabled(drag<0&&valid(future,true));
    }
    void remember(RangedAudioParameter& parameter,float before){
        const auto after=parameter.getValue();
        if(before==after)return;
        refreshHistory();
        if(past.size()>=48)past.erase(past.begin());
        past.push_back({&parameter,before,after});future.clear();
        refreshHistory();
    }
    void stepHistory(bool redo){
        refreshHistory();
        if(!(redo?redoTone:undoTone).isEnabled())return;
        auto& from=redo?future:past;
        auto edit=from.back();from.pop_back();
        (redo?past:future).push_back(edit);
        edit.parameter->beginChangeGesture();
        edit.parameter->setValueNotifyingHost(redo?edit.after:edit.before);
        edit.parameter->endChangeGesture();
        updateRigBar();repaint();
    }
    void toggleVoice(AudioParameterBool& param){
        const float before=param.get()?1.f:0.f;
        param.beginChangeGesture();param.setValueNotifyingHost(param.get()?0.f:1.f);param.endChangeGesture();
        remember(param,before);updateRigBar();
    }
    void translate(){
        russian=uiRussian();
        saveTone.setButtonText(uiText("Save","Сохранить"));
        presetsMenu.kicker=uiText("PRESET","ПРЕСЕТ");
        previous.setTitle(uiText("Preview previous factory preset","Послушать предыдущий заводской пресет"));
        next.setTitle(uiText("Preview next factory preset","Послушать следующий заводской пресет"));
        previous.setTooltip(previous.getTitle());next.setTooltip(next.getTitle());
        presetsMenu.setTooltip(uiText("Open the preset library","Открыть библиотеку пресетов"));
        calibrate.setButtonText(uiText("Calibrate","Калибр."));tunerButton.setButtonText(uiText("Tuner","Тюнер"));
        calibrate.setTitle(uiText("Calibrate guitar input","Калибровка входа гитары"));
        calibrate.setTooltip(calibrate.getTitle());
        voice.setButtonText("Modern");
        classic.setTooltip(uiText("Original Lead response","Исходный отклик канала Lead"));
        undoTone.setTitle(uiText("Undo tone edit","Отменить правку звука"));
        redoTone.setTitle(uiText("Redo tone edit","Повторить правку звука"));
        undoTone.setTooltip(undoTone.getTitle());redoTone.setTooltip(redoTone.getTitle());
        language.setButtonText(russian?"RU":"EN");
        language.setTooltip(uiText("Switch to Russian","Переключить на английский"));
        skinButton.setTitle(uiText("Settings and appearance","Настройки и оформление")+"  /  "+proc.palette().name);
        skinButton.setTooltip(skinButton.getTitle());
        restorePower.setButtonText(uiText("RIFT OFF    ·    Clean guitar, drums muted    ·    Turn RIFT on",
                                          "RIFT ВЫКЛ    ·    Чистый вход, барабаны выключены    ·    Включить RIFT"));
        voice.setTooltip(uiText("Native Lead channels. Modern adds weight to the attack and shortens low string resonance. Classic restores the 0.18 sound.",
                               "Канал Lead встроенных усилителей. Modern подчёркивает атаку и укорачивает гул струн. Classic возвращает звук 0.18."));
        strike.setTooltip(uiText("Razor Lead on the main path. Keep more body after the pick. Switch off to return to Modern or Classic.",
                                 "Канал Lead усилителя Razor в основной ветке. Более плотный звук после удара. Выключи Strike для возврата к Modern или Classic."));
        responseButton.setButtonText(uiText("Response","Отклик"));
        powerButton.setButtonText(uiText("Power amp","Оконечник"));

        masterButton.setButtonText(uiText("Master EQ  /  Draw","Мастер EQ  /  Рисовать"));
        masterButton.setTooltip(uiText("Parametric and dynamic EQ after both paths. Draw up to four curves.",
                                      "Параметрический и динамический EQ после обеих веток. До четырёх кривых."));
        catalog.setButtonText(uiText("+ Add effect","+ Добавить"));
        boardRevision=-1;
        drums.setButtonText(uiText("Drums","Барабаны"));
        scenes.setButtonText(uiText("Live · Scenes","Сцены · Сет"));
        scenes.setTooltip(uiText("Scenes, songs, setlists and MIDI","Сцены, песни, сет-листы и MIDI"));
        static constexpr const char* en[]={"PEDALS","AMP","CAB","EQ","FX"};
        static constexpr const char* ru[]={"ПЕДАЛИ","УСИЛИТЕЛЬ","КАБИНЕТ","ЭКВАЛАЙЗЕР","ЭФФЕКТЫ"};
        for(int i=0;i<5;i++)section[i].setButtonText(uiText(en[i],ru[i]));
        bar.translate();
        statusRevision=-1;litBlocks=-1;repaint();
    }
    void updateRigBar(){
        if(russian!=uiRussian())translate();
        const auto r=proc.route();
        const auto program=proc.library.custom.load()?String("U"):String(proc.getCurrentProgram()+1).paddedLeft('0',2);
        presetsMenu.setButtonText(program+"   "+proc.patchName());
        if(boardRevision!=proc.pedals.revision()){
            boardRevision=proc.pedals.revision();
            board.setButtonText(uiText("Board","Педалборд")+"  ("+String(proc.pedals.board().count)+")");
        }
        const bool powered=on(power);
        bypass.setToggleState(powered,dontSendNotification);
        if(restorePower.isVisible()==powered||bypass.getTitle().isEmpty()||powered!=lastPower||lastPowerRU!=russian){
            lastPower=powered;lastPowerRU=russian;
            bypass.setTitle(powered?uiText("Bypass RIFT and mute drums","Выключить обработку и барабаны"):
                                    uiText("Turn RIFT on","Включить RIFT"));
            bypass.setTooltip(bypass.getTitle());
            bar.setVisible(powered);restorePower.setVisible(!powered);
        }
        const bool modern=proc.modernLead->get();

        int mask=0;
        for(int i=0;i<12;i++)if(proc.enabledBlock(i))mask|=1<<i;
        const auto side=r.advanced?proc.parallel.settings():ParallelState{};
        const int paths=!side.on?0:side.solo?1+side.solo:side.blend>=100?4:side.blend<=0?5:1;
        const bool lead=proc.read(channel)==2;
        if(highlight!=docked()||strip.route.pack()!=r.pack()||mask!=litBlocks||secondLane!=paths||
           statusRevision!=proc.rig.revision.load()||shownHead!=proc.ampModel->getIndex()){
            strip.route=r;litBlocks=mask;secondLane=paths;
            shownHead=strip.head=proc.ampModel->getIndex();
            statusRevision=proc.rig.revision.load();
            const auto s=proc.rig.setup();
            toneDeck.refresh(&s);
            const bool failed=proc.rig.status().error.isNotEmpty();
            modelIsNam=s.nam;
            model.liveHead=s.nam?nullptr:&strip.head;
            model.setTooltip(toneDeck.hasCapture()?toneDeck.getTitle():uiText("Choose an amp or NAM","Выбрать усилитель или NAM"));
            model.setButtonText(toneDeck.hasTone()?"TONE3000  A"+String(s.files[2].tone.architecture):s.nam?(failed?uiText("Check NAM","Ошибка NAM"):String("NAM")):
                                String(headNames[shownHead]));
            ampSwitch.setButtonText(proc.enabledBlock(6)?uiText("Amp on","Усил. вкл"):uiText("Amp off","Усил. выкл"));
            ampSwitch.setToggleState(proc.enabledBlock(6),dontSendNotification);
            for(int i=0;i<rift::count;i++)strip.values[i]=val(i);
            for(int i=0;i<7;i++)pedal[i].setToggleState(proc.enabledBlock(effectIds[i]),dontSendNotification);
            arrangeNavigation();repaint();
        }
        toneDeck.refresh();
        const bool nativeLead=lead&&!modelIsNam&&proc.enabledBlock(Route::Amplifier);
        const bool inStrike=nativeLead&&shownHead==int(Head::Razor)&&proc.razorStrike->get();
        strike.setEnabled(nativeLead);
        strike.setToggleState(inStrike,dontSendNotification);
        voice.setToggleState(modern&&!inStrike,dontSendNotification);
        classic.setToggleState(!modern&&!inStrike,dontSendNotification);
        const bool canVoice=(nativeLead&&!inStrike)||(side.on&&side.values[channel]==2&&side.active(Route::Amplifier));
        voice.setEnabled(canVoice);classic.setEnabled(canVoice);
        refreshHistory();
        settings.refresh();
    }
    void installRig(){
        auto add=[this](NavKey& b){keys.push_back(&b);addAndMakeVisible(b);};
        for(auto* b:{&previous,&presetsMenu,&next,&saveTone,&undoTone,&redoTone,&calibrate,&tunerButton,&language,&skinButton,&bypass,
                     &routing,&model,&classic,&voice,&strike,&responseButton,&powerButton,&ampSwitch,&masterButton,&catalog,&board,&drums,&scenes})add(*b);
        for(int i=0;i<5;i++){
            auto& key=section[i];key.face=NavKey::Section;key.index=sectionIds[i];key.lane=&strip;
            key.setComponentID("section"+String(i));key.onClick=[this,i]{selectSection(i);};add(key);
        }
        for(int i=0;i<7;i++){
            auto& key=pedal[i];int id=effectIds[i];
            key.face=NavKey::Effect;key.setComponentID("effect"+String(id));key.setButtonText(GraphBlocks::names[id]);
            key.onClick=[this,id]{editBlock(id);};add(key);
        }
        addChildComponent(toneDeck);
        toneDeck.browse=[this]{settings.setBounds(getLocalBounds());if(toneDeck.hasTone())settings.openCatalog(true);else showPicker();};
        settings.showAmp=[this]{openFullTab(1);};
        addChildComponent(pedalView);addChildComponent(powerView);
        addChildComponent(sceneView);addChildComponent(drumEditor);
        addChildComponent(stage);addChildComponent(eqView);
        addChildComponent(graph);addChildComponent(diagnostics);addChildComponent(settings);
        pedalView.fromChain=powerView.fromChain=settings.fromChain=eqView.fromChain=[this]{return graph.isVisible();};
        eqView.splitActive=[this]{return proc.parallel.enabled();};
        eqView.changed=[this]{proc.dirty();};
        eqView.languageChanged=[this](bool ru){setUiRussian(ru);translate();updateRigBar();};
        eqView.showGraphic=[this]{openFullTab(3);};
        graph.dismissed=[this]{
            const int page=std::exchange(chainReturn,-1);
            updateRigBar();
            if(page==5)showDual(true);
            else if(page==2){showCab(returnCab,true);if(returnGallery)powerView.showGallery();}
            else if(page==3)showEq();
            else arrangeNavigation();
        };
        graph.editBlock=[this](int,int id){editBlock(id);};
        graph.editExternal=[this](int page){if(page==3)showEq();else {settings.setBounds(getLocalBounds());settings.open(page);}};
        powerView.openDual=[this]{showDual(powerView.getY()>0);};
        settings.openMics=[this]{showCab(1,settings.getY()>0);};
        settings.openRoom=[this]{showCab(2,settings.getY()>0);};
        sceneView.showStage=[this]{stage.open();};
        stage.showScenes=[this]{sceneView.open();};
        sceneView.savePreset=[this]{library.openSave();};
        pedalView.changed=[this]{proc.dirty();};
        pedalView.readEffect=[this](int id,int n){return proc.read(GraphBlocks::sliderIds[id][n]);};
        pedalView.writeEffect=[this](int id,int n,float v){change(GraphBlocks::sliderIds[id][n],v);};
        pedalView.effectEnabled=[this](int id){return proc.enabledBlock(id);};
        pedalView.canBypass=[this](int id){return proc.route().advanced||Processor::switchFor(id)>=0;};
        pedalView.toggleEffect=[this](int id){proc.toggleBlock(id);};
        pedalView.applyEffect=[this](int id,const std::array<float,4>& v){
            for(int i=0;i<jmin(4,GraphBlocks::parameterCount(id));++i)change(GraphBlocks::sliderIds[id][i],v[i]);
            if(!proc.enabledBlock(id))proc.toggleBlock(id);
        };
        undoTone.index=0;redoTone.index=1;
        undoTone.onClick=[this]{stepHistory(false);};
        redoTone.onClick=[this]{stepHistory(true);};
        previous.index=0;next.index=1;
        previous.onClick=[this]{library.auditionFactory(proc.getCurrentProgram()-1);};
        next.onClick=[this]{library.auditionFactory(proc.getCurrentProgram()+1);};
        presetsMenu.onClick=[this]{library.open();};
        saveTone.onClick=[this]{library.openSave();};
        language.onClick=[this]{
            setUiRussian(!uiRussian());translate();updateRigBar();
            if(eqView.isVisible())eqView.refresh();
        };
        bypass.onClick=[this]{change(power,!on(power));updateRigBar();};
        drums.onClick=[this]{drumEditor.open();};
        scenes.onClick=[this]{sceneView.open();};
        routing.onClick=[this]{backToChain();};
        model.onClick=[this]{showPicker();};
        strike.onClick=[this]{
            if(proc.ampModel->getIndex()!=int(Head::Razor))return;
            toggleVoice(*proc.razorStrike);
        };
        voice.onClick=[this]{if(!proc.modernLead->get())toggleVoice(*proc.modernLead);};
        classic.onClick=[this]{if(proc.modernLead->get())toggleVoice(*proc.modernLead);};
        powerButton.onClick=[this]{showCab(0,false);};
        ampSwitch.onClick=[this]{if(proc.route().advanced)proc.toggleBlock(6);updateRigBar();};
        masterButton.onClick=[this]{showEq();};
        catalog.onClick=[this]{pedalView.openCatalog(tab==4);};
        board.onClick=[this]{pedalView.openSection(tab==4);};

        translate();updateRigBar();
    }
    Console console{proc};
    CalibrationView calibration;
    LeadResponse response{proc};
    TunerView tunerView{proc.tuner};
    Image originalFace,face;
    TooltipWindow tooltips{this,550};
    int shownSkin=-1,style=0;
    Colour tinted(std::uint32_t argb)const{return proc.palette().tint(argb);}
    void skinMenu(){
        PopupMenu options;
        static_assert(Console::total==Processor::styleCount);
        options.addItem(201,uiText("Quality and pitch","Качество и строй"));
        options.addItem(202,uiText("Diagnostics","Диагностика"));
        options.addItem(203,uiText("Releases on GitHub","Версии на GitHub"));
        options.addSeparator();
        options.addSectionHeader(uiText("Layout","Оформление"));
        for(int i=0;i<Console::total;i++)options.addItem(101+i,Console::names[i],true,i==style);
        options.addSeparator();
        options.addSectionHeader(uiText("Colour","Цвет"));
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
            if(id==201)safe->showQuality();
            else if(id==202)safe->diagnostics.open();
            else if(id==203)URL("https://github.com/maximprokopchuk/RiftAmp/releases").launchInDefaultBrowser();
            else if(id>=101)safe->setStyle(id-101);
            else safe->setSkin(id-1);});
    }
    void refreshTheme(){
        const int index=proc.skin.load();
        if(index==shownSkin&&style==proc.displayStyle.load())return;
        style=proc.displayStyle.load();
        hot=-1;
        shownSkin=index;
        const auto& t=Theme::get(index);
        face=t.artwork(originalFace);
        textCol=t.text;amber=t.accent;ink=t.background;dim=t.tint(0xffb7ab9b);
        bar.applyTheme(t);graph.applyTheme(t);diagnostics.applyTheme(t);
        settings.applyTheme(t);powerView.applyTheme(t);
        for(auto* key:keys)key->applyTheme(t);
        translate();updateRigBar();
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
    static constexpr float dx[]={216,402,586,770,955,1139,1325};
    static constexpr float dy[]={628,628,628,628,628,628,628};
    static constexpr float angle[]={.814f,-.652f,.50f,-.785f,.57f,-.321f,1.10f};
    static constexpr float fx[]={105,471,833,1234};
    static constexpr float fa[]={0.f,-1.06f,0.f,.485f};
    float scale()const{return float(getWidth())/1536.f;}
    Pt loc(const MouseEvent& e)const{
        auto p=e.position/scale();
        if(p.y<244||p.y>=1100)return {-1,-1};
        if(style==1)p.y=p.y<549?105+(p.y-244)*295/305:507+(p.y-549)*517/551;
        else if(style==2){
            if(p.y<939){p.x=246+p.x*1290/1536;p.y=99+(p.y-244)*750/695;}
            else p.y=849+(p.y-939)*175/161;
        }else p.y-=76;
        return p;
    }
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
        refreshTheme();bar.animate();updateRigBar();bypass.advancePower();
        bool refresh=false,moved=false;
        for(int i=0;i<rift::count;i++)if(shown[i]!=val(i)){shown[i]=val(i);refresh=true;}
        if(proc.getCurrentProgram()!=previousProgram){refresh=true;previousProgram=proc.getCurrentProgram();}
        for(int c=0;c<2;c++){
            float newLevel=jmax(displayLevel[c]-2,Decibels::gainToDecibels(proc.peaks[c].exchange(0.f),-70.f));
            moved|=displayLevel[c]!=newLevel;displayLevel[c]=newLevel;
        }
        if(response.isVisible())response.refresh();
        if(refresh)repaint();
        else if(moved){
            repaint((Rect(1314,10,135,72)*scale()).getSmallestIntegerContainer());
            if(style==1)repaint((Rect(50,257,904,286)*scale()).getSmallestIntegerContainer());
        }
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
        auto* par=proc.pars[id];const float before=par->getValue();
        par->beginChangeGesture();proc.write(id,value,true);par->endChangeGesture();
        if(id!=power)remember(*par,before);
        repaint();
    }
public:
    PracticeBar& rhythmBar(){return bar;}
    explicit Panel(Processor& p,const std::atomic<bool>* monitor=nullptr):AudioProcessorEditor(p),proc(p),bar(p),calibration(p,monitor){
        addAndMakeVisible(bar);
        addChildComponent(restorePower);
        restorePower.setComponentID("Restore power");
        restorePower.setColour(TextButton::buttonColourId,Colour(0xffffb16a));
        restorePower.setColour(TextButton::textColourOffId,Colour(0xff22170f));
        restorePower.onClick=[this]{change(power,1.f);updateRigBar();};
        installRig();
        drumEditor.setStandalone(monitor!=nullptr);
        calibrate.setComponentID("cal");

        calibrate.onClick=[this]{calibration.open();};
        addChildComponent(calibration);
        responseButton.setTitle("Adjust Lead response");
        responseButton.onClick=[this]{response.open();};
        addChildComponent(response);
        tunerButton.setComponentID("tune");tunerButton.setTitle("Open chromatic tuner");
        addChildComponent(tunerView);
        tunerButton.onClick=[this]{tunerView.show();};
        addChildComponent(library);
        skinButton.onClick=[this]{skinMenu();};
        originalFace=ImageCache::getFromMemory(riftArtBegin,int(reinterpret_cast<uintptr_t>(riftArtEnd)-reinterpret_cast<uintptr_t>(riftArtBegin)));
        refreshTheme();
        layoutControls();
        setOpaque(true);setResizable(true,false);setResizeLimits(720,559,1536,1192);
        if(auto* con=getConstrainer())con->setFixedAspectRatio(1536./1192.);
        setSize(990,768);displayLevel[0]=displayLevel[1]=-70;
        startTimerHz(30);
    }
    void arrangeNavigation(){
        auto place=[this](NavKey& b,float x,float y,float w,float h,bool show=true){
            b.setVisible(show);
            if(show)b.setBounds((Rect(x,y,w,h)*scale()).toNearestInt());
        };
        place(previous,199,17,51,58);place(presetsMenu,252,11,376,70);place(next,630,17,51,58);
        place(saveTone,690,18,128,56);place(undoTone,826,17,62,58);place(redoTone,892,17,62,58);
        place(calibrate,967,17,101,58);place(tunerButton,1072,17,98,58);
        place(language,1180,17,68,58);place(skinButton,1250,17,61,58);place(bypass,1453,11,70,70);
        const bool inside=chainOrigin>=0;
        highlight=docked();
        const int selected=highlight<0?tab:highlight==5?2:highlight;
        for(int i=0;i<5;i++){
            section[i].setToggleState(selected==i,dontSendNotification);
            place(section[i],290+i*247,99,235,65,!inside);
        }
        const String path=secondLane==2?"A solo":secondLane==3?"B solo":secondLane==4?"B 100%":secondLane==5?"A 100%":secondLane?"A+B":"";
        routing.setTooltip(secondLane==3||secondLane==4?
            uiText("Only B is audible. Open the mixer in Chain to listen to A.","Слышно только B. Открой микшер в цепи, чтобы услышать A."):
            uiText("View the signal path and edit routing","Показать цепь и изменить порядок обработки"));
        model.kicker=secondLane?uiText("PATH A  /  AMP · NAM","ПУТЬ A  /  УСИЛ. · NAM"):uiText("AMP / NAM","УСИЛ. / NAM");
        routing.setButtonText(inside?uiText("<  Back to chain","<  К цепи"):uiText("Chain","Цепь")+(path.isEmpty()?String():"  ·  "+path));
        routing.face=inside?NavKey::Link:NavKey::Map;
        routing.setToggleState(inside,dontSendNotification);
        place(routing,18,103,inside?318:252,56);
        const bool amp=tab==1,effects=tab==0||tab==4;
        place(model,18,175,327,62,amp);
        const bool capture=amp&&toneDeck.hasCapture();
        toneDeck.setVisible(capture);
        if(capture){
            const int bottom=style==1?914:style==2?939:982;
            toneDeck.setBounds((Rect(0,244,1536,float(bottom-244))*scale()).toNearestInt());
        }
        const bool razor=amp&&!modelIsNam&&shownHead==int(Head::Razor);
        const bool native=amp&&!capture;
        const int voiceX=strip.route.advanced?376:498;
        place(classic,voiceX,180,139,52,native);place(voice,voiceX+142,180,149,52,native);
        place(strike,voiceX+303,180,132,52,razor&&!capture);
        place(responseButton,strip.route.advanced?849:1041,180,194,52,native);
        place(powerButton,strip.route.advanced?1056:1253,180,strip.route.advanced?216:260,52,native);
        place(ampSwitch,1307,180,210,52,amp&&strip.route.advanced);
        place(masterButton,1035,180,472,53,tab==3);
        for(int i=0;i<7;i++)place(pedal[i],20+(i%4)*226,180,216,52,effects&&((i>=4)==(tab==4)));
        place(board,984,180,245,52,effects);
        place(catalog,1240,180,273,52,effects);
        place(drums,14,1117,154,56);place(scenes,1356,1117,163,56);
        const auto transportBounds=(Rect(176,1099,1168,92)*scale()).toNearestInt();
        if(bar.getParentComponent()==this)bar.setBounds(transportBounds);
        restorePower.setBounds(transportBounds.reduced(2,5));
    }
    void resized()override{
        arrangeNavigation();
        for(Component* c:std::array<Component*,13>{&library,&sceneView,&drumEditor,&stage,&eqView,&graph,&diagnostics,
                                &pedalView,&powerView,&settings,&calibration,&response,&tunerView}){
            c->setBounds(c->getY()>0&&(c==&settings||c==&powerView||c==&eqView)?pageBounds():getLocalBounds());
        }
    }
    void songFromController(int delta){stage.step(delta);}
    void setStyle(int index){proc.chooseStyle(index);refreshTheme();}
    void setSkin(int index){proc.chooseSkin(index);refreshTheme();}
    ~Panel()override{stopTimer();if(drag>=0)proc.pars[drag]->endChangeGesture();}
    void paint(Graphics& g)override{
        // A host can request a snapshot before the next timer tick. Keep the
        // Razor-only controls, model label and face on the same head.
        if(shownHead!=proc.ampModel->getIndex()||lastPower!=on(power)||highlight!=docked())updateRigBar();
        g.fillAll(ink);g.addTransform(AffineTransform::scale(scale()));
        g.setImageResamplingQuality(Graphics::mediumResamplingQuality);
        g.setGradientFill(ColourGradient(tinted(0xff302c29),0,0,tinted(0xff141313),0,94,false));
        g.fillRect(0,0,1536,94);
        g.drawImage(face,23,19,161,53,122,16,208,64);
        {
            Graphics::ScopedSaveState save(g);
            g.addTransform(AffineTransform::translation(-1177,0).scaled(.51f,.88f).translated(1320,6));
            meter(g);
        }
        if(g.getClipBounds().getBottom()<=94)return;
        g.setColour(tinted(0xff1d1b1a));g.fillRect(0,94,1536,74);

        g.setColour(tinted(0xff242221));g.fillRect(0,168,1536,76);
        g.setColour(tinted(0xff393631));for(int y:{93,167,243,1099})g.drawHorizontalLine(y,0,1536);
        if(chainOrigin>=0){
            const String path=secondLane?uiText("Path A","Ветка A"):uiText("Signal chain","Цепочка сигнала");
            label(g,{375,99,849,65},path+"   /   "+(tab==1?uiText("Amp","Усилитель"):uiText("Graphic EQ","Графический EQ")),29,textCol);
            label(g,{1280,99,220,65},uiText("Esc   Back","Esc   Назад"),24,dim);
        }

        if(tab==1&&!toneDeck.hasCapture()&&!strip.route.advanced)
            label(g,{357,180,136,52},"LEAD",21,dim);
        if(tab==1&&toneDeck.hasCapture()){
            g.setColour(textCol);g.setFont(FontOptions(25.f,Font::bold));
            g.drawText(toneDeck.modelName(),373,182,907,50,Justification::centredLeft);
        }
        if(tab==3)label(g,{22,180,486,53},uiText("GRAPHIC EQ    /    9 BANDS","ГРАФИЧЕСКИЙ EQ    /    9 ПОЛОС"),24,amber);
        if(tab==1)console.art.select(Head(strip.head),shownSkin);
        // Keep all original control geometry and inverse-map pointer gestures in loc().
        auto rack=[&](int from,int to,int x,int y,int dest){
            Graphics::ScopedSaveState save(g);
            if(!g.reduceClipRegion(Rectangle<int>(0,y,1536,dest-y)))return;
            g.addTransform(AffineTransform::translation(float(-x),float(-from))
                           .scaled(1536.f/(1536-x),float(dest-y)/(to-from)).translated(0,float(y)));
            if(style)console.paint(g,hot,displayLevel);
            else{g.drawImageAt(face,0,0);controls(g);}
        };
        if(style==1){rack(105,400,0,244,549);rack(507,1024,0,549,1100);}
        else if(style==2){rack(99,849,246,244,939);rack(849,1024,0,939,1100);}
        else rack(168,1024,0,244,1100);
    }
    void setTab(int t){
        tab=t;updateRigBar();layoutControls();if(style)console.arrange(style,tab);hot=-1;
        arrangeNavigation();repaint();
    }
    bool keyPressed(const KeyPress& key)override{
        if(chainOrigin>=0&&key==KeyPress::escapeKey){backToChain();return true;}
        return false;
    }
    void mouseMove(const MouseEvent& e)override{
        int h=hit(loc(e));
        if(hot!=h){hot=h;repaint();}
        setMouseCursor(h<0?MouseCursor::NormalCursor:style==2&&h<=output?
                       MouseCursor::LeftRightResizeCursor:MouseCursor::UpDownResizeCursor);
    }
    void mouseExit(const MouseEvent&)override{hot=-1;repaint();}
    void mouseDown(const MouseEvent& e)override{
        auto p=loc(e);if(p.y<0)return;
        if(style){
            if(auto option=console.optionAt(p);option>=0){change(tab==1?channel:cabType,option);return;}
            if(auto sw=console.switchAt(p);sw>=0){change(sw,!on(sw));return;}
        }else{
            if(tab==1&&center(768,847,633,63).contains(p)){change(channel,int((p.x-452)/211));return;}
            if(tab==2&&center(432,800,620,85).contains(p)){change(cabType,(int(val(cabType))+(p.x<267?2:1))%3);return;}
            for(const auto& sw:switches)if(sw.box.contains(p)){change(sw.id,!on(sw.id));return;}
        }
        int id=hit(p);
        if(id<0)return;
        if(e.getNumberOfClicks()>1||e.mods.isRightButtonDown()){change(id,preset(0)[id]);return;}
        hot=drag=id;auto* par=proc.pars[id];
        beforeDrag=par->getValue();dragGeneration=proc.library.generation.load();
        par->beginChangeGesture();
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
        if(drag>=0){
            auto& par=*proc.pars[drag];par.endChangeGesture();drag=-1;
            if(dragGeneration==proc.library.generation.load())remember(par,beforeDrag);
            refreshHistory();
        }
        hot=hit(loc(e));repaint();
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        int id=hit(loc(e));if(id<0||w.deltaY==0)return;
        auto& s=spec[id];float inc=jmax(s.step,(s.hi-s.lo)*(e.mods.isShiftDown()?.002f:.012f));
        change(id,jlimit(s.lo,s.hi,val(id)+(w.deltaY>0?inc:-inc)));
    }
};
inline AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
}
