#pragma once
#include "ToneView.h"
#include "NamLibrary.h"
namespace rift {
// All file and kernel work happens outside processBlock. Import validates a
// complete replacement before switching either slot away from its old sound.
class RigView final:public Component {
    Processor& proc;
    NamLibrary shelf{proc};
    TextButton libraryButton{"NAM library"};
    ToneView catalog{proc};
    TextButton browse{"Browse tones"};
    Image brand=toneLogo();
    bool online=false;
    TextButton close{"Done"},loadModel{"Load .nam"},enableModel{"Use NAM"},clearModel{"Remove"};
    TextButton openIR[2],removeIR[2],flip{"Invert B"},autoAlign{"Auto align"},reset{"Reset phase"};
    TextButton enablePair{"Dual cab"},switchCab{"Cabinet on"},tuning{"Low Tune"};
    ComboBox source[2],live,bounce;
    Slider blend,offset;
    std::unique_ptr<SliderParameterAttachment> link;
    std::unique_ptr<ComboBoxParameterAttachment> liveLink,bounceLink;
    std::unique_ptr<ButtonParameterAttachment> tuneLink;
    std::unique_ptr<FileChooser> browser;
    TextButton tabs[3],heads[headCount];
    int selected=-1;
    void refreshHead(){
        selected=proc.ampModel->getIndex();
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
    bool dual=false,nam=false;
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(690,490);}
    void change(const std::function<void(RigSetup&)>& edit){
        auto setup=proc.rig.setup();
        edit(setup);
        const bool ok=proc.configureRig(setup);
        message=ok?String():proc.rig.status().error;
        sync();
    }
    void pick(int index){
        browser=std::make_unique<FileChooser>(index==2?"Choose a Neural Amp Modeler capture":"Choose a cabinet IR",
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
        enablePair.setToggleState(dual,dontSendNotification);
        enablePair.setButtonText(dual?"Dual cab on":"Dual cab off");
        flip.setToggleState(data.invert,dontSendNotification);
        autoAlign.setToggleState(data.align,dontSendNotification);
        enableModel.setEnabled(names[2].isNotEmpty());clearModel.setEnabled(names[2].isNotEmpty());
        enableModel.setToggleState(nam,dontSendNotification);
        enableModel.setButtonText(nam?"NAM on":"Use NAM");
        switchCab.setToggleState(proc.enabledBlock(Route::Cabinet),dontSendNotification);
        switchCab.setButtonText(proc.enabledBlock(Route::Cabinet)?"Cabinet on":"Cabinet off");
        for(int i=0;i<3;i++)tabs[i].setToggleState(i==page,dontSendNotification);
        refreshHead();resized();repaint();
    }
    void commitDelay(){
        if(std::abs(proc.rig.setup().offsetMs-offset.getValue())>.00001)
            change([this](RigSetup& s){s.offsetMs=offset.getValue();});
    }
public:
    explicit RigView(Processor& p):proc(p){
        setComponentID("rigView");setWantsKeyboardFocus(true);
        const char* labels[]={"Amp / NAM","Cabinets / IR","Quality & pitch"};
        for(int i=0;i<3;++i){
            tabs[i].setButtonText(labels[i]);tabs[i].onClick=[this,i]{open(i);};
            addAndMakeVisible(tabs[i]);
        }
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
            addAndMakeVisible(source[i]);
            openIR[i].onClick=[this,i]{pick(i);};
            source[i].onChange=[this,i]{
                int id=source[i].getSelectedId()-1;
                if(id<0)return;
                change([=](RigSetup& s){(i?s.b:s.a)=id;s.dual=true;});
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
        addAndMakeVisible(browse);browse.setComponentID("browseTones");
        browse.onClick=[this]{catalog.open(accent);};
        addAndMakeVisible(libraryButton);addChildComponent(shelf);
        libraryButton.onClick=[this]{shelf.open(accent);};
        shelf.onBrowse=browse.onClick;
        catalog.onSignOut=[this]{shelf.clearOnline();};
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
        for(auto* s:{&blend,&offset}){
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
        applyTheme(*scheme);
    }
    void applyTheme(const Theme& theme){
        scheme=&theme;accent=theme.accent;
        for(auto* child:getChildren()){
            if(auto* b=dynamic_cast<TextButton*>(child)){
                b->setColour(TextButton::buttonColourId,theme.tint(0xff362e26));
                b->setColour(TextButton::buttonOnColourId,accent);
                b->setColour(TextButton::textColourOffId,theme.text);
                b->setColour(TextButton::textColourOnId,Colours::black);
            }
            if(auto* box=dynamic_cast<ComboBox*>(child)){
                box->setColour(ComboBox::backgroundColourId,theme.background);
                box->setColour(ComboBox::textColourId,theme.text);
                box->setColour(ComboBox::arrowColourId,accent);
                box->setColour(ComboBox::outlineColourId,theme.tint(0xff6a5747));
            }
        }
        for(auto* s:{&blend,&offset}){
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
            message=index==2?"Cannot read model. Choose a .nam file up to 8 MiB.":"Cannot read IR. Choose a WAV up to 4 MiB.";
            repaint();return false;
        }
        f.name=file.getFileName();
        change([&](RigSetup& s){
            s.files[index]=std::move(f);
            if(index==2)s.nam=true;
            else{(index?s.b:s.a)=3;s.dual=true;}
        });
        if(message.isEmpty()&&index!=2&&!proc.enabledBlock(Route::Cabinet)){
            proc.toggleBlock(Route::Cabinet);sync();
        }
        return message.isEmpty();
    }
    void openLibrary(){open(0);shelf.open(accent);}
    void open(int index){
        shelf.setVisible(false);
        catalog.setVisible(false);
        page=jlimit(0,2,index);message.clear();sync();
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void refresh(){
        if(isVisible()&&selected!=proc.ampModel->getIndex())refreshHead();
        if(isVisible()&&(stamp!=proc.rig.revision.load()||switchCab.getToggleState()!=proc.enabledBlock(Route::Cabinet)))sync();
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
        for(int i=0;i<3;++i)put(tabs[i],-1,24+i*173,20,167,40);
        put(close,-1,569,20,96,40);
        shelf.setBounds(getLocalBounds());put(libraryButton,0,390,364,158,39);
        catalog.setBounds(getLocalBounds());put(browse,0,229,364,151,39);
        for(int i=0;i<headCount;++i)put(heads[i],0,29+i*128,109,120,40);
        put(loadModel,0,29,248,190,39);put(enableModel,0,230,248,153,39);put(clearModel,0,394,248,130,39);
        put(switchCab,page==0?0:1,page==0?29:527,page==0?306:78,137,36);
        put(enablePair,1,374,78,143,36);
        for(int i=0;i<2;i++){
            put(source[i],1,75,127+i*45,360);put(openIR[i],1,445,127+i*45,112);
            put(removeIR[i],1,567,127+i*45,97);
        }
        put(blend,1,151,226,513);
        put(autoAlign,1,29,277,145);put(flip,1,184,277,125);put(reset,1,319,277,132);
        put(offset,1,151,329,513);
        put(live,2,195,131,233);put(bounce,2,195,179,233);put(tuning,2,29,323,170,41);
    }
    void paint(Graphics& g)override{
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
                "Bass, Mid and Treble feed the gain stages. Start with Bass at 3 for clarity."
            };
            title("AMP MODEL",29,73,230,19,true);
            title(nam?"Turn NAM off below to select a built-in amp.":hints[proc.ampModel->getIndex()],29,153,632,16);
            title("NEURAL AMP MODELER",29,204,238,17,true);
            title(names[2].isEmpty()?"No model loaded":names[2],274,204,385,17);
            title(nam?String(int(info.modelRate))+" Hz     /     Rate conversion delay: "+String(info.latency)+" samples":
                      "Turn off the cabinet for captures that include a speaker.",182,309,469,16,true);
            g.drawImageWithin(brand,b.getX()+29,b.getY()+367,181,31,RectanglePlacement::centred);
            title(online?"TONE3000 preview. Saving this session restores the native amp on reopen.":
                         "Only local files are embedded in projects. Check licenses before sharing.",29,406);
        }else if(page==1){
            title("CABINET MIXER",29,81,300,21,true);
            for(int i=0;i<2;i++)title(i?"B":"A",35,129+i*45,34,21,true);
            title("Blend to B",29,228,122);title("B offset",29,330,118);
            title(dual?"Shift: "+String(info.shift)+" smp":"Single cab",467,280,193,16,true);
            const auto data=info.alignment;
            title(!dual?"Single cabinet mode uses the original Cab page.":
                autoAlign.getToggleState()&&data.confidence<=0?"No reliable match. Only manual settings are active.":
                "B polarity: "+String(info.inverted?"inverted":"normal")+"     /     "+
                    (data.confidence>0?"Correlation: "+String(data.confidence,2):String("Manual alignment")),29,377,630,17,true);
            title("Mono or stereo WAV, up to 200 ms. Ribbon Blend affects factory slots only.",29,409,630,16);
        }else{
            title("NATIVE AMP OVERSAMPLING",29,85,600,20,true);
            title("Live playback",29,134,160);title("Offline export",29,181,160);
            title("Classic 2x preserves the original sound. High 4x uses more CPU.",29,229);
            title("Offline applies when the DAW signals an offline bounce. NAM uses its own rate.",29,257);
            title("TRANSPOSE",29,288,270,18,true);
            title("Use for sustained low notes and down-tuned guitars.",216,327,450,16);
            title("For chords and fast attacks, compare with Low Tune off.",29,387);
            title("Transpose at zero passes the original pitch in either mode.",29,415);
        }
        title(message.isEmpty()?(page==1?"Positive offset delays B. Negative offset delays A.":""):message,29,449,632,15,true);
    }
};
}
