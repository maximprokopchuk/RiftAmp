#pragma once
#include "ToneView.h"
#include "NamLibrary.h"
#include "CabArt.h"
#include "AssetList.h"
#include "AmpTile.h"
namespace rift {
// All file and kernel work happens outside processBlock. Import validates a
// complete replacement before switching either slot away from its old sound.
class RigView final:public Component {
    Processor& proc;
    NamLibrary shelf{proc};
    CabButton libraryButton{"NAM library"};
    ToneView catalog{proc};
    CabButton browse{"Browse tones"};

    bool online=false,directLibrary=false;
    int64 bookmark=0;
    OnlineTone tone;
    CabButton close{"Done"},loadModel{"Load .nam"};
    CabButton openIR[2],removeIR[2],flip{"Invert B"},autoAlign{"Auto align"},reset{"Reset phase"};
    CabButton enablePair{"Dual cab"},switchCab{"Cabinet on"},tuning{"Low Tune"};
    ComboBox source[2],live,bounce;
    StringArray irPaths;
    Slider blend,offset,filters[2];
    std::unique_ptr<SliderParameterAttachment> filterLinks[2];
    std::unique_ptr<SliderParameterAttachment> link;
    std::unique_ptr<ComboBoxParameterAttachment> liveLink,bounceLink;
    std::unique_ptr<ButtonParameterAttachment> tuneLink;
    std::unique_ptr<FileChooser> browser;
    CabButton tabs[3],forget[3],prev,next;
    AmpTile heads[headCount],imports[3];
    struct Capture {File path;int preview=-1;bool current=false;};
    std::vector<Capture> choices;
    std::vector<RigFile> previews;
    int first=0;
    void rememberTone(const RigFile& f){
        // Bounded, editor-only previews. No files, auth tokens or persistent index.
        for(auto i=previews.begin();i!=previews.end();++i)
            if(i->tone.reference()==f.tone.reference()&&i->tone.key==f.tone.key){previews.erase(i);break;}
        previews.insert(previews.begin(),f);
        if(previews.size()>6)previews.pop_back();
        first=0;
    }
    void updateChoices(const RigSetup& setup){
        const auto& file=setup.files[2];
        choices.clear();
        if(!file.bytes.isEmpty())choices.push_back({file.source,-1,true});
        for(int i=0;i<int(previews.size());++i){
            auto& t=previews[i].tone;
            if(file.online&&t.reference()==file.tone.reference()&&t.key==file.tone.key)continue;
            choices.push_back({{},i,false});
        }
        for(const auto& path:shelf.files())if(path!=file.source)choices.push_back({path,-1,false});
        first=std::min(first,std::max(0,(int(choices.size())-1)/3*3));
        prev.setEnabled(first>0);next.setEnabled(first+3<int(choices.size()));
        for(int i=0;i<3&&i+first<int(choices.size());++i){
            auto item=choices[i+first];
            auto& button=imports[i];
            const auto* f=item.current?&file:item.preview>=0?&previews[item.preview]:nullptr;
            bool web=f&&f->online;
            String name=web?f->tone.model:f?f->name:item.path.getFileName();
            if(name.isEmpty()&&f)name=f->name;
            button.image=web?f->tone.cover:Image();
            button.origin=web?"TONE3000":item.path==File{}?uiText("Project","Проект"):String("NAM");
            button.setButtonText(name);button.setTitle(name);
            button.setTooltip(web?f->tone.title+" / "+name:name);
            button.setToggleState(item.current&&setup.nam,dontSendNotification);
            button.repaint();
        }
    }
    void chooseImport(int slot){
        if(!isPositiveAndBelow(first+slot,int(choices.size())))return;
        auto item=choices[first+slot];first=0;
        if(item.current)change([](RigSetup& s){s.nam=true;});
        else if(item.preview>=0)change([&](RigSetup& s){s.nam=true;s.files[2]=previews[item.preview];});
        else if(!loadFile(2,item.path))sync();
    }
    void removeImport(int slot){
        if(!isPositiveAndBelow(first+slot,int(choices.size())))return;
        auto item=choices[first+slot];
        if(item.path!=File{})shelf.forget(item.path);
        if(item.preview>=0)previews.erase(previews.begin()+item.preview);
        if(item.current){
            if(online)previews.erase(std::remove_if(previews.begin(),previews.end(),[&](const RigFile& f){
                return f.tone.reference()==tone.reference()&&f.tone.key==tone.key;
            }),previews.end());
            change([](RigSetup& s){s.nam=false;s.files[2]={};});
        }else sync();
    }
    bool useNative(){
        if(nam)change([](RigSetup& s){s.nam=false;});
        return !nam;
    }
    CabButton razorLead{"Razor Lead + Strike"};
    bool strikeSelected() const {
        return !nam&&proc.ampModel->getIndex()==int(Head::Razor)&&
               proc.read(channel)==2&&proc.razorStrike->get();
    }
    int selected=-1;
    void refreshHead(){
        selected=proc.ampModel->getIndex();
        razorLead.setToggleState(strikeSelected(),dontSendNotification);
        for(int i=0;i<headCount;++i){
            heads[i].setToggleState(!nam&&i==selected,dontSendNotification);
        }
        repaint();
    }
    int page=0,stamp=-1;
    Theme const* scheme=&Theme::get(0);
    Colour accent{0xffffa448};
    RigInfo info;
    String names[3],message;
    bool dual=false,singleIR=false,nam=false,globalOff=false,laneMuted=false,russian=false;
    String ampBypass;
    String singleName(bool useIR)const{
        if(useIR)return "IR  /  "+names[0];
        auto voice=int(proc.powerStage.read(PowerParameters::Voice));
        return CabArt::name(voice?voice+2:int(proc.read(rift::cabType)));
    }
    float scale()const{return jmax(.01f,jmin((getWidth()-18.f)/960,(getHeight()-14.f)/674));}
    Point<float> origin()const{return {(getWidth()-960*scale())*.5f,(getHeight()-674*scale())*.5f};}
    void labels(){
        russian=uiRussian();globalOff=proc.read(rift::power)<.5f;
        ampBypass=toneBypass(proc);laneMuted=CabArt::laneMuted(proc);
        close.setButtonText(CabArt::closeLabel(fromChain&&fromChain()));
        libraryButton.setButtonText(uiText("NAM library","Библиотека NAM"));
        browse.setButtonText("TONE3000");
        loadModel.setButtonText(uiText("Import .nam","Импорт .nam"));
        for(int i=0;i<3;i++){
            auto& b=forget[i];
            bool project=first+i<int(choices.size())&&choices[first+i].current;
            b.setButtonText(project?uiText("Unload","Выгрузить"):uiText("Forget","Из списка"));
            auto hint=project?uiText("Unload this model and remove its shortcut. The original file stays on disk.",
                                     "Выгрузить модель и убрать из списка. Файл останется на диске."):
                              uiText("Remove from list. Original file stays on disk.","Убрать из списка. Файл останется на диске.");
            b.setTitle(hint);b.setTooltip(hint);
        }
        for(int i=0;i<2;++i){
            openIR[i].setButtonText(uiText("Import WAV","Импорт WAV"));
            removeIR[i].setButtonText(uiText("Clear IR","Убрать IR"));
            removeIR[i].setTooltip(uiText("Unload the stored IR  /  ","Выгрузить сохранённый IR  /  ")+names[i]);
            filters[i].setTextValueSuffix(uiText(" Hz"," Гц"));
        }
        offset.setTextValueSuffix(uiText(" ms"," мс"));
        switchCab.setButtonText(CabArt::powerLabel(switchCab.getToggleState()));
        auto enabled=switchCab.getToggleState()&&!globalOff&&!laneMuted;
        enablePair.setToggleState(dual&&enabled,dontSendNotification);
        enablePair.setButtonText(dual?uiText("Use single","Один кабинет"):uiText("Use pair","Выбрать пару"));
        enablePair.setTitle(dual?uiText("Switch to ","Перейти на ")+singleName(source[0].getSelectedId()==4):enablePair.getButtonText());
        enablePair.setTooltip(enablePair.getTitle());
        autoAlign.setButtonText(uiText("Auto align","Автофаза"));
        flip.setButtonText(uiText("Flip 2","Инверсия 2"));
        flip.setTooltip(uiText("Reverse cabinet 2 polarity after automatic alignment.",
                               "Изменить полярность кабинета 2 после автовыравнивания."));
        reset.setButtonText(uiText("Reset phase","Сброс фазы"));
        for(int i=0;i<3;++i)tabs[i].setButtonText(CabArt::tab(i));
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
        dual=data.dual;singleIR=data.singleIR;nam=data.nam;online=data.files[2].online;
        tone=data.files[2].tone;bookmark=proc.toneBookmark.load();
        for(int i=0;i<3;i++)names[i]=data.files[i].name;
        if(page==1)irPaths=AssetList::read();
        for(int i=0;i<2;++i){
            auto& box=source[i];
            box.clear(dontSendNotification);
            for(int j=0;j<6;j++)box.addItem(CabArt::name(j),j<3?j+1:j+2);
            removeIR[i].setEnabled(names[i].isNotEmpty());
            if(names[i].isNotEmpty())box.addItem("IR  /  "+names[i],4);
            if(names[1-i].isNotEmpty())box.addItem(uiText("Copy  /  ","Копия  /  ")+names[1-i],8);
            if(!irPaths.isEmpty())box.addSectionHeading(uiText("My impulses","Мои импульсы"));
            for(int n=0;n<irPaths.size();++n){
                File file(irPaths[n]);
                box.addItem(file.getFileName()+"   /   "+file.getParentDirectory().getFileName(),9+n);
            }
            box.setSelectedId((i?data.b:data.a)+1,dontSendNotification);
            box.setTooltip(box.getText());
        }
        offset.setValue(data.offsetMs,dontSendNotification);
        flip.setToggleState(data.invert,dontSendNotification);
        autoAlign.setToggleState(data.align,dontSendNotification);
        if(page==0)updateChoices(data);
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
    std::function<bool()> fromChain;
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
        for(auto* b:{&close,&loadModel,&enablePair,&switchCab,&autoAlign,&flip,&reset,&tuning})
            addAndMakeVisible(b);
        for(int i=0;i<2;i++){
            openIR[i].setButtonText("Load WAV");addAndMakeVisible(openIR[i]);
            removeIR[i].setButtonText("Remove");removeIR[i].setComponentID(i?"removeB":"removeA");
            addAndMakeVisible(removeIR[i]);
            removeIR[i].onClick=[this,i]{
                change([=](RigSetup& s){
                    auto& slot=i?s.b:s.a;
                    if(!i)s.singleIR=false;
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
                if(isPositiveAndBelow(id-8,irPaths.size())){
                    if(!loadFile(i,File(irPaths[id-8])))sync();
                    return;
                }
                change([=](RigSetup& s){
                    if(id==7){s.files[i]=s.files[1-i];s.dual=true;}
                    if(s.singleIR)s.dual=true;
                    s.singleIR=false;
                    (i?s.b:s.a)=id==7?3:id;
                });
            };
        }
        for(int i=0;i<headCount;++i){
            auto& button=heads[i];
            button.head=i;button.setTitle(headNames[i]);
            button.setComponentID("head"+String(i));
            button.setButtonText(headNames[i]);
            button.onClick=[this,i]{
                if(!useNative())return;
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
            if(!useNative())return;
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
        loadModel.setComponentID("addNAM");libraryButton.setComponentID("myNAM");
        prev.arrow=-1;next.arrow=1;
        prev.setComponentID("previousCaptures");next.setComponentID("nextCaptures");
        prev.onClick=[this]{first=std::max(0,first-3);sync();};
        next.onClick=[this]{first+=3;sync();};
        addAndMakeVisible(prev);addAndMakeVisible(next);
        for(int i=0;i<3;++i){
            addChildComponent(imports[i]);addChildComponent(forget[i]);
            imports[i].setComponentID("capture"+String(i));
            forget[i].setComponentID("forget"+String(i));
            imports[i].onClick=[this,i]{chooseImport(i);};
            forget[i].onClick=[this,i]{removeImport(i);};
        }
        addAndMakeVisible(browse);browse.setComponentID("browseTones");
        browse.onClick=[this]{catalog.open(accent);};
        addAndMakeVisible(libraryButton);addChildComponent(shelf);
        libraryButton.onClick=[this]{shelf.open(accent);};
        shelf.onBrowse=[this]{catalog.openFromLibrary(accent);};
        shelf.onClose=[this]{
            first=0;sync();
            if(directLibrary){directLibrary=false;setVisible(false);}
            else if(isShowing())libraryButton.grabKeyboardFocus();
        };
        catalog.onBack=[this]{
            if(!isShowing())return;
            if(shelf.isVisible())shelf.grabKeyboardFocus();else browse.grabKeyboardFocus();
        };
        catalog.onPreview=[this](const RigFile& f){rememberTone(f);sync();};
        catalog.onSignOut=[this]{shelf.clearOnline();previews.clear();stamp=-1;};
        catalog.onReturnToAmp=[this]{
            shelf.setVisible(false);setVisible(false);
            if(showAmp)showAmp();
        };
        addChildComponent(catalog);
        close.onClick=[this]{setVisible(false);};
        loadModel.onClick=[this]{pick(2);};
        enablePair.onClick=[this]{change([](RigSetup& s){s.dual=!s.dual;s.singleIR=!s.dual&&s.a==3;});};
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
        blend.onValueChange=[this]{if(page==1)repaint();};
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
            if(auto* tile=dynamic_cast<AmpTile*>(child)){
                tile->pal=CabPalette::from(theme);tile->setMouseCursor(MouseCursor::PointingHandCursor);
                tile->repaint();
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
        if(!AssetList::readFile(file,f,index==2)){
            message=index==2?uiText("Cannot read model. Choose a .nam file up to 8 MiB.","Не удалось прочитать модель. Выбери .nam до 8 МиБ."):
                             uiText("Cannot read IR. Choose a WAV up to 4 MiB.","Не удалось прочитать импульс. Выбери WAV до 4 МиБ.");
            repaint();return false;
        }

        change([&](RigSetup& s){
            s.files[index]=std::move(f);
            if(index==2)s.nam=true;
            else{(index?s.b:s.a)=3;s.singleIR=false;s.dual=true;}
        });
        if(message.isEmpty()&&index==2){
            first=0;shelf.include({file});sync();
        }
        if(message.isEmpty()&&index!=2){
            if(!AssetList::update(file))message=AssetList::unsaved();
            sync();return true;
        }
        // Imports respect an explicit host bypass.
        return message.isEmpty();
    }
    void openCatalog(bool current){open(0);catalog.open(accent,current,true);}
    void openLibrary(){open(0);directLibrary=true;shelf.open(accent,true);}
    void open(int index){
        directLibrary=false;
        shelf.setVisible(false);
        catalog.dismiss();
        page=jlimit(0,2,index);first=0;message.clear();sync();
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        if(!isVisible())catalog.dismiss();
    }
    void refresh(){
        if(isVisible()&&(selected!=proc.ampModel->getIndex()||razorLead.getToggleState()!=strikeSelected()))refreshHead();
        if(isVisible()&&(globalOff!=(proc.read(rift::power)<.5f)||russian!=uiRussian()
            ||ampBypass!=toneBypass(proc)||laneMuted!=CabArt::laneMuted(proc))){labels();repaint();}
        if(isVisible()&&(stamp!=proc.rig.revision.load()||bookmark!=proc.toneBookmark.load()||switchCab.getToggleState()!=proc.enabledBlock(Route::Cabinet)))sync();
    }
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        if(catalog.isVisible())return catalog.keyPressed(k);
        if(shelf.isVisible())return shelf.keyPressed(k);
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
        shelf.setBounds(getLocalBounds());catalog.setBounds(getLocalBounds());
        put(libraryButton,0,350,240,158,38);put(browse,0,516,240,147,38);
        put(loadModel,0,209,240,134,38);
        put(prev,0,29,240,39,38);put(next,0,76,240,39,38);
        prev.setVisible(page==0&&choices.size()>3);next.setVisible(prev.isVisible());
        for(int i=0;i<headCount;++i)put(heads[i],0,29+(i%3)*214,69+83*(i/3),206,76);
        put(razorLead,0,349,20,208,40);
        for(int i=0;i<3;++i){
            int x=29+i*214;
            put(imports[i],0,x,289,206,79);put(forget[i],0,x+121,295,79,31);
            bool used=page==0&&first+i<int(choices.size());
            imports[i].setVisible(used);forget[i].setVisible(used);
        }
        if(page==0)put(switchCab,0,29,382,137,36);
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
            laneMuted?uiText("Only lane B is audible. Bring lane A into the mix.","Слышна только ветка B. Добавь ветку A в микс."):
            dual?uiText("Dual active. Single switches to ","Звучит пара. В одиночном режиме будет ")+singleName(source[0].getSelectedId()==4):
                 uiText("Single active  /  ","Одиночный режим  /  ")+singleName(singleIR);
        label(status,231,116,694,sub);
        for(int i=0;i<2;i++){
            int x=34+i*456;
            g.setColour(scheme->tint(0xff242221));g.fillRoundedRectangle(float(x),172,436,168,10);
            g.setColour(line);g.drawRoundedRectangle(float(x),172,436,168,10,1);
            int model=source[i].getSelectedId()-1;
            if(model>=0&&model<=6&&model!=3)g.drawImage(CabArt::image(model<3?model:model-1),{float(x+10),183,146,146},RectanglePlacement::centred);
            else{
                g.setColour(scheme->tint(0xff131313));g.fillRoundedRectangle(x+10.f,183,146,146,8);
                label("IR",x+63,222,62,accent,29,true);label("WAV",x+58,254,64,ink);
            }
            auto mix=i?blend.getValue():100.-blend.getValue();
            label(uiText("Cab ","Кабинет ")+String(i+1)+(dual?"    /    "+String(mix,1)+"%":String()),x+170,181,250,ink,21,true);
            label(i?uiText("High cut","Срез ВЧ"):uiText("Low cut","Срез НЧ"),x,500,425,ink,19,true);
        }
        label(uiText("Cab 2 blend","Доля кабинета 2"),34,354,420,ink,19,true);
        label(uiText("Offset  (− delays 1, + delays 2)","Сдвиг  (− задержка 1, + задержка 2)"),490,354,436,ink,19,true);
        if(dual){
            auto match=info.alignment.confidence;
            auto shift=String(info.shift)+uiText(" samples"," сэмпл.");
            auto phase=info.inverted?uiText("Polarity 2 reversed","Полярность 2 обратная"):uiText("Polarity 2 normal","Полярность 2 прямая");
            label(phase+"   /   "+shift,490,449,436,accent,18);
        }else label(uiText("Blend and phase apply only to the pair.","Баланс и фаза действуют только для пары."),490,449,436,sub,18);
        auto hint=dual&&autoAlign.getToggleState()&&info.alignment.confidence<=0?
            uiText("No match. Using manual alignment.","Нет совпадения. Используется ручной сдвиг."):
            uiText("Importing a WAV selects the pair. Use a mono or stereo file up to 200 ms.",
                   "Импорт WAV включает режим пары. Подойдёт моно или стерео до 200 мс.");
        label(message.isEmpty()?hint:message,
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
            title(uiText("Amp models","Модели усилителей"),29,24,308,24,true);
            if(choices.size()>3)title(String(first/3+1)+" / "+String((int(choices.size())+2)/3),127,244,76,17);
            else title(uiText("My models","Мои модели"),29,244,172,18,true);
            if(choices.empty()){
                g.setColour(scheme->tint(0xff171614));g.fillRoundedRectangle(b.getX()+29.f,b.getY()+289.f,634,79,7);
                title(uiText("Add a .nam file or choose an amp from TONE3000.","Добавь файл .nam или выбери усилитель из TONE3000."),46,303,602,18);
                title(bookmark?uiText("Open TONE3000 to reload the pinned pack.","Открой TONE3000 для загрузки закреплённого набора."):
                    uiText("Your models will appear here.","Здесь появятся твои модели."),46,329,602,15);
            }
            if(nam&&tone.includesCab()&&proc.enabledBlock(Route::Cabinet))
                title(toneCabHint(true,true),182,385,478,16,true);
            else title(nam?String(int(info.modelRate))+uiText(" Hz   /   Latency  "," Гц   /   Задержка  ")+String(info.latency)+uiText(" samples"," сэмпл."):
                uiText("Turn off Cab for a capture that includes a speaker.","Если кабинет уже записан в модели, отключи его здесь."),182,385,480,16);
            title(nam?(online?uiText("TONE3000 preview for this session only.","Модель TONE3000 доступна только в этом сеансе."):
                uiText("Local NAM included in the project.","Локальная NAM сохранена в проекте.")):
                uiText(hints[proc.ampModel->getIndex()],ruHints[proc.ampModel->getIndex()]),29,421,632,16);
            if(message.isEmpty()){
                auto name=nam?(online&&tone.model.isNotEmpty()?tone.model:names[2]):String(headNames[proc.ampModel->getIndex()]);
                title((ampBypass.isEmpty()?uiText("Active","Звучит"):ampBypass)+"   /   "+name,29,449,632,16,true);
            }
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
