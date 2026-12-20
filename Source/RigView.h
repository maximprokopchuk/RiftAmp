#pragma once
#include "ToneView.h"
#include "NamLibrary.h"
#include "CabArt.h"
namespace rift {
// All file and kernel work happens outside processBlock. Import validates a
// complete replacement before switching either slot away from its old sound.
class RigView final:public Component {
    Processor& proc;
    NamLibrary shelf{proc};
    CabButton libraryButton{"NAM library"};
    ToneView catalog{proc};
    CabButton browse{"Browse tones"};
    Image brand=toneLogo();
    bool online=false;
    int64 bookmark=0;
    OnlineTone tone;
    CabButton close{"Done"},loadModel{"Load .nam"},enableModel{"Use NAM"},clearModel{"Remove"};
    CabButton openIR[2],removeIR[2],flip{"Invert B"},autoAlign{"Auto align"},reset{"Reset phase"};
    CabButton enablePair{"Dual cab"},switchCab{"Cabinet on"},tuning{"Low Tune"};
    ComboBox source[2],live,bounce;
    Slider blend,offset,filters[2];
    std::unique_ptr<SliderParameterAttachment> filterLinks[2];
    std::unique_ptr<SliderParameterAttachment> link;
    std::unique_ptr<ComboBoxParameterAttachment> liveLink,bounceLink;
    std::unique_ptr<ButtonParameterAttachment> tuneLink;
    std::unique_ptr<FileChooser> browser;
    CabButton tabs[3],heads[headCount];
    CabButton razorLead{"Razor Lead + Strike"};
    bool strikeSelected() const {
        return !nam&&proc.ampModel->getIndex()==int(Head::Razor)&&
               proc.read(channel)==2&&proc.razorStrike->get();
    }
    int selected=-1;
    void refreshHead(){
        selected=proc.ampModel->getIndex();
        razorLead.setEnabled(!nam);
        razorLead.setToggleState(strikeSelected(),dontSendNotification);
        for(int i=0;i<headCount;++i){
            heads[i].setEnabled(!nam);
            heads[i].setToggleState(!nam&&i==selected,dontSendNotification);
        }
        repaint();
    }
    int page=0,stamp=-1;
    Theme const* scheme=&Theme::get(0);
    Colour accent{0xffffa448};
    RigInfo info;
    String names[3],message;
    bool dual=false,nam=false,globalOff=false,russian=false;
    float scale()const{return jmax(.01f,jmin((getWidth()-18.f)/960,(getHeight()-14.f)/674));}
    Point<float> origin()const{return {(getWidth()-960*scale())*.5f,(getHeight()-674*scale())*.5f};}
    void labels(){
        russian=uiRussian();globalOff=proc.read(rift::power)<.5f;
        close.setButtonText(uiText("Done","Готово"));
        libraryButton.setButtonText(uiText("NAM library","Библиотека NAM"));
        browse.setButtonText(uiText("Browse tones","Каталог"));
        loadModel.setButtonText(uiText("Load .nam","Загрузить .nam"));
        clearModel.setButtonText(uiText("Remove","Убрать"));
        enableModel.setButtonText(nam?uiText("NAM on","NAM вкл."):uiText("Use NAM","Включить NAM"));
        for(int i=0;i<2;++i){
            openIR[i].setButtonText(uiText("Load WAV","Загрузить WAV"));
            removeIR[i].setButtonText(uiText("Remove","Убрать"));
            filters[i].setTextValueSuffix(uiText(" Hz"," Гц"));
        }
        offset.setTextValueSuffix(uiText(" ms"," мс"));
        switchCab.setButtonText(switchCab.getToggleState()?uiText("Cab on","Каб. вкл."):uiText("Cab off","Каб. выкл."));
        auto enabled=switchCab.getToggleState()&&!globalOff;
        enablePair.setToggleState(dual&&enabled,dontSendNotification);
        enablePair.setButtonText(dual?(enabled?uiText("Dual on","Dual вкл."):uiText("Dual bypassed","Dual отключён")):
                                         uiText("Enable Dual","Включить Dual"));
        autoAlign.setButtonText(uiText("Auto align","Автофаза"));
        flip.setButtonText(uiText("Invert 2","Инверсия 2"));
        reset.setButtonText(uiText("Reset phase","Сброс фазы"));
        tabs[0].setButtonText(uiText("Mics","Микрофоны"));tabs[1].setButtonText("Dual / IR");
        tabs[2].setButtonText(uiText("Room","Комната"));
    }
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(690,490);}
    void change(const std::function<void(RigSetup&)>& edit){
        auto setup=proc.rig.setup();
        edit(setup);
        const bool ok=proc.configureRig(setup);
        message=ok?String():proc.rig.status().error;
        sync();
    }
    void pick(int index){
        browser=std::make_unique<FileChooser>(index==2?uiText("Choose a Neural Amp Modeler capture","Выбери модель NAM"):uiText("Choose a cabinet IR","Выбери импульс кабинета"),
                                               File(),index==2?"*.nam":"*.wav;*.wave");
        Component::SafePointer<RigView> safe(this);
        browser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [safe,index](const FileChooser& chooser){
                if(!safe)return;
                auto file=chooser.getResult();
                if(file!=File{})safe->loadFile(index,file);
            });
    }
    void sync(){
        stamp=proc.rig.revision.load();
        const auto data=proc.rig.setup();
        info=proc.rig.status();
        if(info.error.isNotEmpty())message=info.error;
        dual=data.dual;nam=data.nam;online=data.files[2].online;
        tone=data.files[2].tone;bookmark=proc.toneBookmark.load();
        for(int i=0;i<3;i++)names[i]=data.files[i].name;
        for(int i=0;i<2;++i){
            auto& box=source[i];
            box.clear(dontSendNotification);
            for(int j=0;j<3;j++)box.addItem(cabs[j],j+1);
            removeIR[i].setEnabled(names[i].isNotEmpty());
            if(names[i].isNotEmpty())box.addItem(names[i],4);
            box.setSelectedId((i?data.b:data.a)+1,dontSendNotification);
        }
        offset.setValue(data.offsetMs,dontSendNotification);
        flip.setToggleState(data.invert,dontSendNotification);
        autoAlign.setToggleState(data.align,dontSendNotification);
        enableModel.setEnabled(names[2].isNotEmpty());clearModel.setEnabled(names[2].isNotEmpty());
        enableModel.setToggleState(nam,dontSendNotification);
        switchCab.setToggleState(proc.enabledBlock(Route::Cabinet),dontSendNotification);
        labels();
        for(int i=0;i<3;i++)tabs[i].setToggleState(i==page,dontSendNotification);
        refreshHead();resized();repaint();
    }
    void commitDelay(){
        if(std::abs(proc.rig.setup().offsetMs-offset.getValue())>.00001)
            change([this](RigSetup& s){s.offsetMs=offset.getValue();});
    }
public:
    std::function<void()> openMics,openRoom,showAmp;
    explicit RigView(Processor& p):proc(p){
        setComponentID("rigView");setWantsKeyboardFocus(true);
        const char* ids[]={"openMics","dualPage","openRoom"};
        for(int i=0;i<3;++i){
            tabs[i].setComponentID(ids[i]);addAndMakeVisible(tabs[i]);
        }
        tabs[0].onClick=[this]{if(openMics){setVisible(false);openMics();}};
        tabs[2].onClick=[this]{if(openRoom){setVisible(false);openRoom();}};
        enablePair.setComponentID("enablePair");switchCab.setComponentID("cabSwitch");
        close.setComponentID("closeRig");close.primary=true;
        autoAlign.setComponentID("autoAlign");flip.setComponentID("invertB");reset.setComponentID("resetPhase");
        offset.setComponentID("offsetIR");blend.setComponentID("cabBlend");
        for(auto* b:{&close,&loadModel,&enableModel,&clearModel,&enablePair,&switchCab,&autoAlign,&flip,&reset,&tuning})
            addAndMakeVisible(b);
        for(int i=0;i<2;i++){
            openIR[i].setButtonText("Load WAV");addAndMakeVisible(openIR[i]);
            removeIR[i].setButtonText("Remove");removeIR[i].setComponentID(i?"removeB":"removeA");
            addAndMakeVisible(removeIR[i]);
            removeIR[i].onClick=[this,i]{
                change([=](RigSetup& s){
                    auto& slot=i?s.b:s.a;
                    if(slot==3)slot=i;
                    s.files[i]={};
                });
            };
            addAndMakeVisible(source[i]);source[i].setComponentID(i?"sourceB":"sourceA");
            openIR[i].setComponentID(i?"loadB":"loadA");
            auto* p=proc.pars[i?rift::highCut:rift::lowCut];
            filters[i].setComponentID(p->getParameterID());
            filters[i].setTitle(p->getName(64));
            filterLinks[i]=std::make_unique<SliderParameterAttachment>(*p,filters[i]);
            filters[i].setDoubleClickReturnValue(true,p->convertFrom0to1(p->getDefaultValue()));
            openIR[i].onClick=[this,i]{pick(i);};
            source[i].onChange=[this,i]{
                int id=source[i].getSelectedId()-1;
                if(id<0)return;
                change([=](RigSetup& s){(i?s.b:s.a)=id;});
            };
        }
        for(int i=0;i<headCount;++i){
            auto& button=heads[i];
            button.setComponentID("head"+String(i));
            button.setButtonText(headNames[i]);
            button.onClick=[this,i]{
                auto& choice=*proc.ampModel;
                choice.beginChangeGesture();
                choice.setValueNotifyingHost(choice.convertTo0to1(float(i)));
                choice.endChangeGesture();
                refreshHead();
            };
            addAndMakeVisible(button);
        }
        // A shortcut to the existing host parameters. No new head index
        // and no preset load that might overwrite the player's other edits.
        addAndMakeVisible(razorLead);
        razorLead.setComponentID("Razor Lead + Strike");
        razorLead.onClick=[this]{
            if(nam)return;
            SwitchFade::Edit edit(proc.transitions);
            auto set=[](RangedAudioParameter& par,float value){
                const float norm=par.convertTo0to1(value);
                if(par.getValue()==norm)return;
                par.beginChangeGesture();par.setValueNotifyingHost(norm);par.endChangeGesture();
            };
            const bool wasOn=strikeSelected();
            if(!wasOn){
                set(*proc.ampModel,float(Head::Razor));
                set(*proc.pars[channel],2.f);
            }
            set(*proc.razorStrike,wasOn?0.f:1.f);
            refreshHead();
        };
        addAndMakeVisible(browse);browse.setComponentID("browseTones");
        browse.onClick=[this]{catalog.open(accent);};
        addAndMakeVisible(libraryButton);addChildComponent(shelf);
        libraryButton.onClick=[this]{shelf.open(accent);};
        shelf.onBrowse=browse.onClick;
        catalog.onSignOut=[this]{shelf.clearOnline();};
        catalog.onReturnToAmp=[this]{
            shelf.setVisible(false);setVisible(false);
            if(showAmp)showAmp();
        };
        addChildComponent(catalog);
        close.onClick=[this]{setVisible(false);};
        loadModel.onClick=[this]{pick(2);};
        enableModel.onClick=[this]{change([](RigSetup& s){s.nam=!s.nam;});};
        clearModel.onClick=[this]{change([](RigSetup& s){s.nam=false;s.files[2]={};});};
        enablePair.onClick=[this]{change([](RigSetup& s){s.dual=!s.dual;});};
        switchCab.onClick=[this]{proc.toggleBlock(Route::Cabinet);sync();};
        flip.onClick=[this]{change([](RigSetup& s){s.invert=!s.invert;});};
        autoAlign.onClick=[this]{change([](RigSetup& s){s.align=!s.align;});};
        reset.onClick=[this]{change([](RigSetup& s){s.align=s.invert=false;s.offsetMs=0;});};
        for(auto* s:{&blend,&offset,&filters[0],&filters[1]}){
            addAndMakeVisible(s);
            s->setSliderStyle(Slider::LinearHorizontal);
            s->setTextBoxStyle(Slider::TextBoxRight,false,96,32);
        }
        offset.setRange(-20,20,.001);offset.setTextValueSuffix(" ms");
        offset.setDoubleClickReturnValue(true,0);
        offset.onValueChange=[this]{if(!offset.isMouseButtonDown())commitDelay();};
        offset.onDragEnd=[this]{commitDelay();};
        blend.setTextValueSuffix(" %");link=std::make_unique<SliderParameterAttachment>(*proc.cabBlend,blend);
        for(auto* box:{&live,&bounce}){
            box->addItemList(proc.liveQuality->choices,1);addAndMakeVisible(box);
        }
        liveLink=std::make_unique<ComboBoxParameterAttachment>(*proc.liveQuality,live);
        bounceLink=std::make_unique<ComboBoxParameterAttachment>(*proc.bounceQuality,bounce);
        tuning.setClickingTogglesState(true);
        tuneLink=std::make_unique<ButtonParameterAttachment>(*proc.lowTune,tuning);
        labels();applyTheme(*scheme);
    }
    void applyTheme(const Theme& theme){
        scheme=&theme;accent=theme.accent;
        for(auto* child:getChildren()){
            if(auto* b=dynamic_cast<CabButton*>(child)){
                b->pal=CabPalette::from(theme);b->setMouseCursor(MouseCursor::PointingHandCursor);
                b->repaint();
            }
            if(auto* box=dynamic_cast<ComboBox*>(child)){
                box->setColour(ComboBox::backgroundColourId,theme.background);
                box->setColour(ComboBox::textColourId,theme.text);
                box->setColour(ComboBox::arrowColourId,accent);
                box->setColour(ComboBox::outlineColourId,theme.tint(0xff6a5747));
            }
        }
        for(auto* s:{&blend,&offset,&filters[0],&filters[1]}){
            s->setColour(Slider::trackColourId,accent);
            s->setColour(Slider::thumbColourId,theme.text);
            s->setColour(Slider::textBoxTextColourId,theme.text);
            s->setColour(Slider::textBoxBackgroundColourId,theme.background);
        }
        repaint();
    }
    bool loadFile(int index,const File& file){
        if(!isPositiveAndBelow(index,3))return false;
        RigFile f;
        const int maxSize=index==2?ExternalRig::limitNam:ExternalRig::limitIR;
        FileInputStream stream(file);
        if(!stream.openedOk()||stream.getTotalLength()<=0||stream.getTotalLength()>maxSize||
           stream.readIntoMemoryBlock(f.bytes,maxSize+1)!=size_t(stream.getTotalLength())||f.bytes.getSize()>size_t(maxSize)){
            message=index==2?uiText("Cannot read model. Choose a .nam file up to 8 MiB.","Не удалось прочитать модель. Выбери .nam до 8 МиБ."):
                             uiText("Cannot read IR. Choose a WAV up to 4 MiB.","Не удалось прочитать импульс. Выбери WAV до 4 МиБ.");
            repaint();return false;
        }
        f.name=file.getFileName();
        change([&](RigSetup& s){
            s.files[index]=std::move(f);
            if(index==2)s.nam=true;
            else{(index?s.b:s.a)=3;s.dual=true;}
        });
        // An import selects the pair but respects an explicit host bypass.
        return message.isEmpty();
    }
    void openCatalog(bool current){open(0);catalog.open(accent,current,true);}
    void openLibrary(){open(0);shelf.open(accent);}
    void open(int index){
        shelf.setVisible(false);
        catalog.setVisible(false);
        page=jlimit(0,2,index);message.clear();sync();
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void refresh(){
        if(isVisible()&&(selected!=proc.ampModel->getIndex()||razorLead.getToggleState()!=strikeSelected()))refreshHead();
        if(isVisible()&&(globalOff!=(proc.read(rift::power)<.5f)||russian!=uiRussian())){labels();repaint();}
        if(isVisible()&&(stamp!=proc.rig.revision.load()||bookmark!=proc.toneBookmark.load()||switchCab.getToggleState()!=proc.enabledBlock(Route::Cabinet)))sync();
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        if(catalog.isVisible()){catalog.setVisible(false);return true;}
        setVisible(false);return true;
    }
    void resized()override{
        auto b=card();
        auto put=[&](Component& c,int forPage,int x,int y,int w,int h=35){
            c.setVisible(forPage<0||forPage==page);
            c.setBounds(b.getX()+x,b.getY()+y,w,h);
        };
        auto cab=[&](Component& c,int x,int y,int w,int h=42){
            c.setVisible(page==1);
            if(page==1)c.setBounds((Rectangle<float>(float(x),float(y),float(w),float(h))*scale()+origin()).toNearestInt());
        };
        for(int i=0;i<3;++i)cab(tabs[i],213+i*145,28,139,46);
        if(page==1)cab(close,818,28,108,46);else put(close,-1,569,20,96,40);
        shelf.setBounds(getLocalBounds());put(libraryButton,0,390,364,158,39);
        catalog.setBounds(getLocalBounds());put(browse,0,229,364,151,39);
        for(int i=0;i<headCount;++i)put(heads[i],0,29+i*106,109,101,40);
        put(razorLead,0,454,65,206,35);
        put(loadModel,0,29,248,190,39);put(enableModel,0,230,248,153,39);put(clearModel,0,394,248,130,39);
        if(page==0)put(switchCab,0,29,306,137,36);
        else cab(switchCab,673,28,129,46);
        cab(enablePair,34,113,179);
        for(int i=0;i<2;i++){
            int x=34+i*456;
            cab(source[i],x+170,225,250);cab(openIR[i],x+170,280,144);cab(removeIR[i],x+320,280,100);
            cab(filters[i],x,535,432);
        }
        cab(blend,34,390,432);cab(offset,490,390,432);
        cab(autoAlign,34,446,150);cab(flip,193,446,120);cab(reset,322,446,144);
        for(auto* s:{&blend,&offset,&filters[0],&filters[1]})
            s->setTextBoxStyle(Slider::TextBoxRight,false,roundToInt(109*scale()),roundToInt(33*scale()));
        put(live,2,195,131,233);put(bounce,2,195,179,233);put(tuning,2,29,323,170,41);
    }
    void paintDual(Graphics& g)const{
        g.fillAll(Colour(0xd9070708));g.addTransform(AffineTransform::scale(scale()).translated(origin()));
        auto pal=CabPalette::from(*scheme);
        auto line=pal.line,sub=pal.sub,ink=pal.text;
        g.setColour(pal.panel);g.fillRoundedRectangle(0,0,960,674,18);
        g.setColour(line);g.drawRoundedRectangle(1,1,958,672,17,2);
        for(int y:{95,589})g.drawHorizontalLine(y,1.f,959.f);
        auto label=[&](String s,int x,int y,int w,Colour colour,int size=19,bool strong=false){
            g.setColour(colour);g.setFont(FontOptions(float(size),strong?Font::bold:Font::plain));
            g.drawFittedText(s,x,y,w,36,Justification::centredLeft,1,.85f);
        };
        label(uiText("CAB","КАБИНЕТ"),34,31,174,ink,28,true);
        const auto status=globalOff?uiText("RIFT is bypassed. Changes are saved.","RIFT отключён. Настройки сохранятся."):
            !switchCab.getToggleState()?uiText("Cab is off. Changes are saved.","Кабинет отключён. Настройки сохранятся."):
            dual?uiText("Two cabinets selected. Single mic settings are saved.","Выбрана пара. Настройки микрофонов одиночного кабинета сохранены."):
                 uiText("Single cabinet selected. Enable Dual to hear this pair.","Работает один кабинет. Включи Dual, чтобы услышать пару.");
        label(status,231,116,694,sub);
        for(int i=0;i<2;i++){
            int x=34+i*456;
            g.setColour(scheme->tint(0xff242221));g.fillRoundedRectangle(float(x),172,436,168,10);
            g.setColour(line);g.drawRoundedRectangle(float(x),172,436,168,10,1);
            int model=source[i].getSelectedId()-1;
            if(model>=0&&model<3)g.drawImage(CabArt::image(model),{float(x+10),183,146,146},RectanglePlacement::centred);
            else{
                g.setColour(scheme->tint(0xff131313));g.fillRoundedRectangle(x+10.f,183,146,146,8);
                label("IR",x+63,222,62,accent,29,true);label("WAV",x+58,254,64,ink);
            }
            label(uiText("Cab ","Кабинет ")+String(i+1),x+170,181,250,ink,21,true);
            label(i?uiText("High cut","Срез ВЧ"):uiText("Low cut","Срез НЧ"),x,500,425,ink,19,true);
        }
        label(uiText("Cab 2 blend","Доля кабинета 2"),34,354,420,ink,19,true);
        label(uiText("Offset  (− delays 1, + delays 2)","Сдвиг  (− задержка 1, + задержка 2)"),490,354,436,ink,19,true);
        if(dual){
            auto match=info.alignment.confidence;
            auto shift=uiText("Shift  ","Сдвиг  ")+String(info.shift)+uiText(" samples"," сэмпл.");
            auto phase=info.inverted?uiText("inverted","инверсия"):uiText("normal","без инверсии");
            label(autoAlign.getToggleState()&&match<=0?uiText("No match. Using manual alignment.","Нет совпадения. Использован ручной сдвиг."):
                  shift+"   /   "+phase,490,449,436,accent,18);
        }
        label(message.isEmpty()?uiText("Each slot accepts three stock cabs or a mono/stereo WAV up to 200 ms. Loading a WAV enables Dual.",
            "В каждом слоте три базовых кабинета или WAV до 200 мс, моно/стерео. Загрузка WAV включает Dual."):message,
            34,611,892,message.isEmpty()?sub:accent,18);
    }
    void paint(Graphics& g)override{
        if(page==1){paintDual(g);return;}
        auto b=card();
        auto title=[&](String s,int x,int y,int w=620,float h=17.f,bool active=false){
            g.setColour(active?accent:scheme->text);g.setFont(FontOptions(h,active?Font::bold:Font::plain));
            g.drawFittedText(s,b.getX()+x,b.getY()+y,w,30,Justification::centredLeft,1,.75f);
        };
        g.fillAll(Colour(0xc0000000));
        g.setColour(scheme->tint(0xff211e1a));g.fillRoundedRectangle(b.toFloat(),14);
        g.setColour(scheme->tint(0xff64584d));g.drawRoundedRectangle(b.toFloat(),14,1);
        if(page==0){
            static constexpr const char* hints[]={
                "Original RIFT amp. Choose Clean, Crunch or Lead on the Amp page.",
                "British crunch with a bright attack. Roll back Gain for open chords.",
                "Deep lows, scooped mids and a slower recovery. Try a boost for tighter riffs.",
                "Focused lows and forward mids. Try Lead for fast palm mutes.",
                "Bass, Mid and Treble feed the gain stages. Start with Bass at 3 for clarity.",
                "Use Strike on Razor Lead for a harder attack and shorter low end."
            };
            static constexpr const char* ruHints[]={
                "Усилитель RIFT. Выбери Clean, Crunch или Lead на панели усилителя.",
                "Британский кранч с яркой атакой. Убавь Gain для открытых аккордов.",
                "Глубокий низ, мягкая середина. Добавь буст для собранных риффов.",
                "Упругий низ и выразительная середина. Попробуй Lead для быстрых риффов.",
                "Эквалайзер стоит перед перегрузом. Начни с Bass на 3 для ясности.",
                "Для сухой атаки и короткого баса включи Razor Lead + Strike."
            };
            static_assert(std::size(hints)==headCount&&std::size(ruHints)==headCount);
            title(uiText("AMP / NAM","УСИЛИТЕЛЬ / NAM"),29,24,515,23,true);
            title(uiText("AMP MODEL","МОДЕЛЬ УСИЛИТЕЛЯ"),29,73,415,19,true);
            title(nam?uiText("Turn NAM off below to select a built-in amp.","Отключи NAM, чтобы выбрать встроенный усилитель."):
                uiText(hints[proc.ampModel->getIndex()],ruHints[proc.ampModel->getIndex()]),29,153,632,16);
            title(tone.pack?"TONE3000    /    A"+String(tone.architecture)+(nam?"    /    ON":"    /    OFF"):String("NEURAL AMP MODELER"),29,204,238,17,true);
            title(names[2].isEmpty()?uiText("No model loaded","Модель не загружена"):names[2],274,204,385,17);
            if(nam&&tone.includesCab()&&proc.enabledBlock(Route::Cabinet))
                title(toneCabHint(true,true),182,309,469,16,true);
            else title(nam?String(int(info.modelRate))+uiText(" Hz     /     Rate conversion delay  "," Гц     /     Задержка пересчёта  ")+String(info.latency)+uiText(" samples"," сэмпл."):
                      uiText("Turn off the cabinet for captures that include a speaker.","Если в модели уже есть кабинет, отключи его в RIFT."),182,309,469,16,true);
            g.drawImageWithin(brand,b.getX()+29,b.getY()+367,181,31,RectanglePlacement::centred);
            if(!online&&bookmark)title("TONE3000   /   A"+String(int(bookmark&3))+uiText(" pack pinned. Sign in and load a model to use it.",
                " закреплён. Войди в каталог и загрузи модель."),29,406);
            else title(online?uiText("TONE3000 preview. Saving this session restores the native amp on reopen.","Демо TONE3000. При открытии проекта вернётся встроенный усилитель."):
                         uiText("Only local files are embedded in projects. Check licenses before sharing.","В проект встраиваются только локальные модели. Учитывай их лицензии."),29,406);
        }else{
            title(uiText("QUALITY & PITCH","КАЧЕСТВО И СТРОЙ"),29,24,515,23,true);
            title(uiText("NATIVE AMP OVERSAMPLING","ОВЕРСЭМПЛИНГ УСИЛИТЕЛЯ"),29,85,600,20,true);
            title(uiText("Live playback","Игра"),29,134,160);title(uiText("Offline export","Экспорт"),29,181,160);
            title(uiText("Classic 2x preserves the original sound. High 4x uses more CPU.","Classic 2x сохраняет исходный звук. High 4x сильнее нагружает процессор."),29,229);
            title(uiText("Offline applies when the DAW signals an offline bounce. NAM uses its own rate.","При офлайн-экспорте режим задаёт DAW. У NAM своя частота обработки."),29,257);
            title(uiText("TRANSPOSE","ТРАНСПОНИРОВАНИЕ"),29,288,530,18,true);
            title(uiText("Use for sustained low notes and down-tuned guitars.","Для длинных низких нот и пониженного строя."),216,327,450,16);
            title(uiText("For chords and fast attacks, compare with Low Tune off.","Для аккордов и быстрой атаки сравни звук с отключённым Low Tune."),29,387);
            title(uiText("Transpose at zero passes the original pitch in either mode.","При нулевом Transpose оба режима сохраняют высоту звука."),29,415);
        }
        title(message,29,449,632,15,true);
    }
};
}
