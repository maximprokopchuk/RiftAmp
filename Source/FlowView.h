#pragma once
#include "ToneView.h"
#include "FlowCanvas.h"
#include "FlowPicker.h"
#include "FlowInspector.h"

namespace rift {
class FlowView final:public Component,private Timer {
    using N=FlowNode;
    using Key=graph::Button;
    Processor& proc;
    FlowCanvas canvas;
    Viewport port;
    FlowInspector inspector;
    FlowPicker picker;
    Key fit,info,starter,done,undo,redo,plus,masterKey,cancel,on,edit,files,swap,copy,split,remove,serial,upper,lower;
    graph::Palette colours;
    std::unique_ptr<FileChooser> browser;
    Flow data;
    int selected=-1,gap=-1;
    unsigned stamp=0,generation=0;
    bool showingInfo=false,overview=false,replacing=false,directTone=false,gesture=false,recorded=false,legacy=true;
    String title,message;
    struct Step {
        Flow flow;
        int selection;
        bool legacy;
        int slot=-1;
        std::shared_ptr<RigSetup> asset;
    };
    std::vector<Step> past,future;
    Step snapshot(int slot=-1){
        Step s{data,selected,legacy,slot,{}};
        if(slot>=0)s.asset=std::make_shared<RigSetup>(proc.source(slot).setup());
        return s;
    }
    void warn(String text={}){
        message=text.isNotEmpty()?text:uiText("No more slots for this type or depth. The chain is unchanged.",
                                              "Достигнут лимит блоков или вложенности. Цепь сохранена без изменений.");
        repaint();
    }
    bool stale()const{return generation!=proc.library.generation.load()||stamp!=proc.matrix.revision.load();}
    void load(int index,bool reveal=true){
        generation=proc.library.generation.load();stamp=proc.matrix.revision.load();
        legacy=!proc.matrix.active();data=proc.flowSnapshot();
        showingInfo=false;selected=jmin(index,data.count-1);
        if(selected<0)selected=data.find(N::Native,0,Route::Amplifier);
        if(selected<0&&data.count)selected=0;
        if(selected>=0&&data.nodes[selected].kind==N::Divider)selected=data.find(N::Mix,data.nodes[selected].slot);
        message.clear();picker.setVisible(false);refresh();
        if(reveal)canvas.reveal(selected);
    }
    void resetHistory(){past.clear();future.clear();gesture=recorded=false;}
    bool commit(Flow next,int index,bool reveal=true,int slot=-1,const RigSetup* setup=nullptr){
        if(stale()){resetHistory();load(-1);return false;}
        if(!next.valid()){warn();return false;}
        auto previous=snapshot(slot);
        if(setup&&!proc.source(slot).configure(*setup)){
            warn(proc.source(slot).status().error);return false;
        }
        // Never replay unrelated host automation from a stale UI snapshot.
        auto now=proc.flowSnapshot();
        for(int i=0;i<rift::count;++i)if(next.banks[0].values[i]==data.banks[0].values[i])
            next.banks[0].values[i]=now.banks[0].values[i];
        if(next.voices[0]==data.voices[0])next.voices[0]=now.voices[0];
        if(next.banks[0].head==data.banks[0].head)next.banks[0].head=now.banks[0].head;
        if(!proc.applyFlow(next)){
            if(previous.asset)proc.source(slot).configure(*previous.asset);
            warn();return false;
        }
        if(!gesture||!recorded){
            if(past.size()>=40)past.erase(past.begin());
            past.push_back(std::move(previous));future.clear();recorded=gesture;
        }
        load(index,reveal);return true;
    }
    void step(bool forward){
        if(stale()){resetHistory();load(-1);return;}
        auto& from=forward?future:past;auto& to=forward?past:future;
        if(from.empty())return;
        auto& item=from.back();
        auto prior=snapshot(item.slot);
        if(item.asset&&!proc.source(item.slot).configure(*item.asset)){
            warn(proc.source(item.slot).status().error);return;
        }
        if(!proc.applyFlow(item.flow)){warn();return;}
        if(item.legacy){proc.matrix.clear();proc.dirty();}
        const int index=item.selection;
        from.pop_back();to.push_back(std::move(prior));load(index);
    }
    void choose(int i){
        if(!isPositiveAndBelow(i,data.count))return;
        selected=i;showingInfo=false;message.clear();picker.setVisible(false);refresh();canvas.reveal(selected);
    }
    int family()const{
        auto& n=data.nodes[selected];
        if(n.kind==N::Native&&n.block==Route::Amplifier)return FlowPicker::amps;
        if(n.kind==N::Native&&n.block==Route::Cabinet)return FlowPicker::cabs;
        int id=n.kind==N::PedalFX?pedalGuide::byType(n.pedal.type):pedalGuide::byBlock(n.block);
        return id<0?-1:pedalGuide::entries[id].group;
    }
    bool plan(Flow& next,int block,int model,Pedal::Type type={}){
        next=data;
        if(replacing)next.erase(gap);
        if(!(block<0?next.addPedal(gap,Pedal::make(type)):next.addBlock(gap,block,model)))return false;
        auto& n=next.nodes[gap];
        if(replacing){
            auto& old=data.nodes[gap];
            if(old.kind==n.kind&&(n.kind==N::PedalFX||old.block==block)){
                n.slot=old.slot;n.pedal.id=old.slot;
                next.banks=data.banks;
                if(block==Route::Amplifier&&model>=0)next.banks[n.slot].head=model;
                if(block==Route::Cabinet&&model>=0){
                    next.voices[n.slot]=std::max(0,model-2);
                    next.banks[n.slot].values[cabType]=float(std::min(2,model));
                }
            }
            n.enabled=n.pedal.enabled=old.enabled;
        }
        return next.valid();
    }
    void browseTone(){
        if(!browseOnline||!picker.isVisible()||stale())return;
        Flow next;
        if(!plan(next,Route::Amplifier,-1)){warn();return;}
        const int index=gap,slot=next.nodes[index].slot;
        ToneDestination target;
        if(replacing&&data.nodes[index].kind==N::Native&&data.nodes[index].block==Route::Amplifier)
            target.existing=slot;
        target.replace=replacing;
        target.label=replacing?uiText("Replace ","Заменить ")+FlowCanvas::title(data.nodes[index],data)
                              :uiText("Add amplifier","Добавить усилитель");
        StringArray path;
        for(int i=0;i<index;++i){
            const auto& n=data.nodes[i];
            if(n.kind==N::Split)path.add(String(n.slot+1)+"A");
            if(n.kind==N::Divider)path.set(path.size()-1,String(n.slot+1)+"B");
            if(n.kind==N::Mix)path.remove(path.size()-1);
        }
        if(!path.isEmpty())target.label+=uiText("   /   Path ","   /   Ветка ")+path.joinIntoString("  ›  ");
        Component::SafePointer<FlowView> safe(this);
        target.apply=[safe,next,index,slot,version=stamp,preset=generation](const RigFile& file)->String{
            if(!safe||!safe->isVisible()||!safe->picker.isVisible()||safe->gap!=index||
               version!=safe->proc.matrix.revision.load()||preset!=safe->proc.library.generation.load())
                return uiText("Chain changed. Return to Chain and select a position again.",
                              "Цепь изменилась. Вернись к цепи и выбери место ещё раз.");
            auto setup=safe->proc.source(slot).setup();
            setup.nam=true;setup.files[2]=file;
            if(safe->commit(next,index,true,slot,&setup))return {};
            return safe->message.isNotEmpty()?safe->message:uiText("Could not load this model.","Не удалось загрузить модель.");
        };
        browseOnline(std::move(target));
    }
    void insert(int block,int model,Pedal::Type type={},const File& file={}){
        if(!picker.isVisible()||stale())return;
        Flow next;
        if(!plan(next,block,model,type)){warn();return;}
        auto& n=next.nodes[gap];
        if(n.external){
            RigFile asset;
            const bool amp=block==Route::Amplifier;
            if(!AssetList::readFile(file,asset,amp)){
                warn(amp?uiText("Choose a .nam file up to 8 MiB.","Выбери .nam до 8 МиБ."):
                         uiText("Choose a WAV impulse up to 4 MiB.","Выбери импульс WAV до 4 МиБ."));return;
            }
            auto s=proc.source(n.slot).setup();s.files[amp?2:0]=std::move(asset);
            if(amp)s.nam=true;
            else{s.dual=false;s.singleIR=true;s.a=3;}
            commit(next,gap,true,n.slot,&s);return;
        }
        if(n.kind==N::Native&&(block==Route::Amplifier||block==Route::Cabinet)){
            auto s=proc.source(n.slot).setup();
            if(block==Route::Amplifier?s.nam:s.dual||s.singleIR){
                if(block==Route::Amplifier)s.nam=false;else s.dual=s.singleIR=false;
                commit(next,gap,true,n.slot,&s);return;
            }
        }
        commit(next,gap);
    }
    void pickFile(int block){
        const bool amp=block==Route::Amplifier;
        browser=std::make_unique<FileChooser>(amp?uiText("Choose NAM","Выбрать NAM"):uiText("Choose IR","Выбрать IR"),
                                              File(),amp?"*.nam":"*.wav;*.wave");
        Component::SafePointer<FlowView> safe(this);
        browser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
          [safe,block](const FileChooser& c){
            if(safe&&safe->isVisible()&&c.getResult()!=File{})safe->insert(block,-1,{},c.getResult());
          });
    }
    void duplicate(){
        Flow next=data;
        if(!next.duplicate(selected)){warn();return;}
        auto& n=data.nodes[selected];const int i=selected+1;
        if(!n.external){commit(next,i);return;}
        const int dst=next.nodes[i].slot;
        auto src=proc.source(n.slot).setup(),out=proc.source(dst).setup();
        if(n.block==Route::Amplifier){out.files[2]=src.files[2];out.nam=true;}
        else{auto nam=std::move(out.files[2]);bool active=out.nam;out=std::move(src);out.files[2]=std::move(nam);out.nam=active;}
        commit(next,i,true,dst,&out);
    }
    void branch(int start,int end){
        Flow next=data;
        if(next.split(start,end))commit(next,end+2);else warn();
    }
    void join(int keep){
        Flow next=data;
        const int slot=data.nodes[selected].slot,first=next.find(N::Split,slot);
        if(next.join(slot,keep))commit(next,first);
    }
    void adjust(int param,float value){
        if(!isPositiveAndBelow(selected,data.count))return;
        Flow next=data;
        auto& n=next.nodes[selected];
        if(n.kind==N::Native)next.banks[n.slot].values[param]=value;
        else if(n.kind==N::PedalFX)n.pedal.adjust(param,value);
        else{
            auto& m=next.mixers[n.slot];
            switch(param){
                case 0:m.blend=value;break;
                case 1:m.solo=int(value);break;
                case 2:m.levelA=value;break;
                case 3:m.levelB=value;break;
                case 4:m.panA=value;break;
                case 5:m.panB=value;break;
                case 6:m.invertA=value>.5f;break;
                case 7:m.invertB=value>.5f;break;
            }
        }
        commit(next,selected,false);
    }
    int guide()const{
        if(!isPositiveAndBelow(selected,data.count))return -1;
        const auto& n=data.nodes[selected];
        if(n.kind==N::PedalFX)return pedalGuide::byType(n.pedal.type);
        return n.kind==N::Native?pedalGuide::byBlock(n.block):-1;
    }
    void startValues(){
        auto next=data;auto& n=next.nodes[selected];
        if(n.kind==N::PedalFX){
            n.pedal=Pedal::starter(n.pedal.type);n.pedal.id=n.slot;
        }else{
            const auto v=pedalGuide::pathModel(n.block).starter;
            for(int j=0;j<GraphBlocks::parameterCount(n.block);j++)
                next.banks[n.slot].values[GraphBlocks::sliderIds[n.block][j]]=v[j];
        }
        n.enabled=n.pedal.enabled=true;commit(next,selected);
    }
    void refresh(){
        auto label=[&](Key& key,String name,bool visible=true,bool active=false){
            key.palette=colours;key.glow=colours.signal[0];
            key.setButtonText(name);key.setTitle(name);key.setToggleState(active,dontSendNotification);
            key.setVisible(visible);
        };
        bool picking=picker.isVisible();
        const bool valid=isPositiveAndBelow(selected,data.count);
        const auto n=valid?data.nodes[selected]:N{};
        bool unit=!picking&&valid&&n.unit(),mix=!picking&&valid&&!n.unit();
        bool full=unit&&n.kind==N::Native&&!n.slot&&guide()<0;
        label(fit,uiText("Fit chain","Вся цепь"),true,overview);
        label(info,uiText("Guide","Советы"),unit&&guide()>=0,showingInfo);
        label(starter,uiText("Starter","Стартовые"),unit&&guide()>=0);
        bool rig=unit&&n.kind==N::Native&&(n.block==Route::Amplifier||(!n.slot&&n.block==Route::Cabinet));
        label(done,uiText("‹  Main panel","‹  К панели"));
        label(undo,uiText("Undo","Отменить"),!picking);label(redo,uiText("Redo","Повтор"),!picking);
        undo.available(!past.empty()&&!picking);redo.available(!future.empty()&&!picking);
        label(plus,uiText("+ Add block","+ Блок"),!picking,true);
        label(masterKey,uiText("Master EQ","Мастер EQ"),!picking);
        label(cancel,uiText("Cancel","Отмена"),picking);
        label(on,n.enabled?uiText("On","Вкл."):uiText("Off","Выкл."),unit,n.enabled);
        label(edit,uiText("Open","Открыть"),full);
        label(files,n.block==Route::Amplifier?"TONE3000":"IR / Duo",rig);
        label(swap,uiText("Replace","Замена"),unit);
        label(copy,uiText("Copy","Копия"),unit);
        label(split,uiText("+ Parallel","+ Параллель"),unit);
        label(remove,uiText("Delete","Удалить"),unit);
        label(serial,uiText("Join in series","Соединить подряд"),mix);
        label(upper,uiText("Keep only A","Оставить A"),mix);label(lower,uiText("Keep only B","Оставить B"),mix);
        title=picking?(replacing?uiText("Replace block","Замена блока"):uiText("Insert here","Вставить здесь")):
              !valid?uiText("Empty chain","Пустая цепь"):mix?uiText("Mixer ","Микшер ")+String(n.slot+1):
              FlowCanvas::title(n,data);
        OnlineTone tone;
        bool missing=false;
        for(int slot=0;slot<Flow::maxBanks;++slot){
            const auto model=proc.source(slot).currentTone();
            canvas.setOnlineModel(slot,model.model);
            if(unit&&n.external&&n.block==Route::Amplifier&&n.slot==slot)tone=model;
        }
        if(tone.pack)title="TONE3000   /   A"+String(tone.architecture);
        else if(unit&&n.external){
            auto s=proc.source(n.slot).setup();
            missing=n.block==Route::Amplifier&&!s.nam;
            title+="  "+s.files[n.block==Route::Amplifier?2:0].name;
        }
        inspector.setVisible(!picking&&!showingInfo);inspector.update(data,selected,colours,tone,missing);
        canvas.update(data,selected,colours);
        resized();canvas.markGap(picking&&!replacing?gap:-1);repaint();
    }
    void timerCallback()override{
        if(!isShowing()||gesture)return;
        if(stale()){resetHistory();load(-1);return;}
        const auto& a=data.banks[0];
        bool changed=proc.currentHead()!=a.head||proc.powerStage.snapshot().voice!=data.voices[0];
        for(int i=0;!changed&&i<rift::count;i++)changed=std::abs(proc.read(i)-a.values[i])>.0001f;
        if(changed&&!picker.isVisible()){resetHistory();load(selected,false);}
    }
public:
    std::function<void()> dismissed;
    std::function<void(int,int)> editBlock;
    std::function<void(int)> editExternal;
    std::function<void(ToneDestination)> browseOnline;
    std::function<bool()> connected;
    void clearOnlineHistory(){resetHistory();}
    void resumeFromCatalog(){
        if(stale()){resetHistory();load(-1);}
        else if(picker.isVisible()){
            if(directTone)cancel.onClick();
            else picker.open(colours,replacing,FlowPicker::amps);
        }
        if(isShowing())grabKeyboardFocus();
    }
    explicit FlowView(Processor& p):proc(p){
        setComponentID("graphView");setOpaque(true);setWantsKeyboardFocus(true);
        port.setComponentID("flowPort");addAndMakeVisible(port);port.setViewedComponent(&canvas,false);port.setScrollBarsShown(true,true);
        port.setScrollBarThickness(11);
        addChildComponent(picker);addChildComponent(inspector);
        auto key=[&](Key& k,const char* id,std::function<void()> fn){
            k.setComponentID(id);k.onClick=std::move(fn);addChildComponent(k);
        };
        key(fit,"fit",[this]{overview=!overview;canvas.showAll(overview);refresh();canvas.reveal(selected);});
        key(info,"guide",[this]{showingInfo=!showingInfo;refresh();});
        key(starter,"starter",[this]{startValues();});
        key(done,"done",[this]{setVisible(false);if(dismissed)dismissed();});
        key(undo,"undo",[this]{step(false);});key(redo,"redo",[this]{step(true);});
        key(plus,"add",[this]{openPicker(data.count);});
        key(masterKey,"master",[this]{editBlock(0,14);});
        key(cancel,"cancel",[this]{picker.setVisible(false);message.clear();refresh();});
        key(on,"bypass",[this]{
            Flow next=data;auto& n=next.nodes[selected];n.enabled=n.pedal.enabled=!n.enabled;commit(next,selected);
        });
        key(edit,"edit",[this]{editBlock(0,data.nodes[selected].block);});
        key(files,"external",[this]{
            if(data.nodes[selected].block==Route::Cabinet){editExternal(1);return;}
            openPicker(selected,true,FlowPicker::amps);directTone=true;browseTone();
        });
        key(swap,"replace",[this]{openPicker(selected,true,family());});
        key(copy,"duplicate",[this]{duplicate();});
        key(split,"split",[this]{branch(selected,selected+1);});
        key(remove,"remove",[this]{Flow next=data;next.erase(selected);commit(next,selected);});
        key(serial,"serial",[this]{join(0);});key(upper,"keepA",[this]{join(1);});key(lower,"keepB",[this]{join(2);});
        canvas.select=[this](int i){choose(i);};
        canvas.add=[this](int i){openPicker(i);};
        canvas.move=[this](int i,int to){
            if(picker.isVisible())return;
            Flow next=data;int index=next.move(i,to);
            if(index>=0)commit(next,index);
        };
        picker.connected=[this]{return connected&&connected();};
        picker.tone=[this]{browseTone();};
        picker.cancel=cancel.onClick;
        picker.split=[this]{branch(gap,gap);};
        picker.native=[this](int block,int model){if(model<0)pickFile(block);else insert(block,model);};
        picker.pedal=[this](Pedal::Type type){insert(-1,0,type);};
        inspector.change=[this](int id,float v){adjust(id,v);};
        inspector.gesture=[this](bool start){gesture=start;recorded=false;};
    }
    void applyTheme(const Theme& theme){colours.set(theme);if(isVisible())refresh();}
    void open(){
        bool changed=stale();
        if(!changed){
            // A full editor may have changed a host parameter while the map was hidden.
            const auto& a=data.banks[0];
            bool external=proc.currentHead()!=a.head||proc.powerStage.snapshot().voice!=data.voices[0];
            for(int i=0;!external&&i<rift::count;i++)external=std::abs(proc.read(i)-a.values[i])>.0001f;
            if(external)resetHistory();
        }
        if(changed)resetHistory();
        load(changed?-1:selected);
        setVisible(true);toFront(true);startTimerHz(8);
    }
    void openPicker(int i,bool replace=false,int group=-1){
        if(i<0||i>data.count||(replace&&i==data.count))return;
        gap=i;replacing=replace;directTone=false;showingInfo=false;message.clear();picker.open(colours,replace,group);refresh();
    }
    void focusNode(int index){choose(index);}
    void focusBlock(int id){
        const int i=data.find(N::Native,0,id);
        if(i>=0)choose(i);
        else{
            auto g=pedalGuide::byBlock(id);
            openPicker(data.count,false,g<0?-1:pedalGuide::entries[g].group);
        }
    }
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey){if(picker.isVisible())cancel.onClick();else done.onClick();return true;}
        if(k.getModifiers().isCommandDown()&&(k.getKeyCode()=='Z'||k.getKeyCode()=='z')){
            if(!picker.isVisible())step(k.getModifiers().isShiftDown());return true;
        }
        return false;
    }
    void visibilityChanged()override{if(!isVisible())stopTimer();}
    void resized()override{
        auto place=[&](Component& c,float x,float y,float w,float h=36){
            c.setBounds(graph::Box(x,y,w,h).transformedBy(AffineTransform::scale(getWidth()/960.f,getHeight()/730.f)).toNearestInt());
        };
        place(done,12,12,135);place(undo,387,12,82);place(redo,475,12,82);
        place(fit,571,12,107);place(masterKey,692,12,121);place(plus,820,12,128);place(cancel,820,12,128);
        const float y=picker.isVisible()?358:460;
        place(port,0,60,960,y-60);
        canvas.fit(port.getWidth(),port.getHeight());
        place(picker,10,y+42,940,286);place(inspector,10,y+50,940,174);
        place(on,219,y+8,60);place(edit,285,y+8,89);place(files,380,y+8,119);
        place(info,285,y+8,89);place(starter,380,y+8,119);
        place(swap,505,y+8,102);place(copy,613,y+8,82);place(split,701,y+8,137);place(remove,844,y+8,104);
        place(serial,471,y+8,181);place(upper,660,y+8,141);place(lower,807,y+8,141);
    }
    void paint(Graphics& g)override{
        g.fillAll(colours.panel);
        g.addTransform(AffineTransform::scale(getWidth()/960.f,getHeight()/730.f));
        graph::label(g,{161,10,212,40},uiText("Signal chain","Цепь сигнала"),23,colours.ink,Justification::centredLeft);
        float y=picker.isVisible()?358:460;
        graph::label(g,{16,y+5,200,40},title,19,colours.signal[0],Justification::centredLeft);
        if(showingInfo&&!picker.isVisible()&&guide()>=0){
            const auto& e=pedalGuide::entries[guide()];
            auto note=[&](juce::Rectangle<int> r,const String& text,bool strong){
                g.setColour(strong?colours.ink:colours.muted);g.setFont(Font(FontOptions(strong?18.f:16.f)));
                g.drawFittedText(text,r,Justification::centredLeft,3,.8f);
            };
            note({20,510,392,70},e.description.text(),true);
            note({20,584,392,91},e.tip.text(),false);
            for(int i=0;i<4;i++){
                auto& d=pedalGuide::model(e).controls[i];
                if(!d.label||!*d.label||(e.chain()&&i>=GraphBlocks::parameterCount(e.block)))continue;
                int x=433+(i%2)*265,row=513+(i/2)*83;
                graph::label(g,{float(x),float(row),240,23},pedalGuide::controlLabel(d.label),17,colours.signal[0],Justification::centredLeft);
                note({x,row+23,242,56},e.notes[i].text(),false);
            }
        }
        const bool mix=selected>=0&&!data.nodes[selected].unit();
        String tip=picker.isVisible()?uiText("Select a type, then a model. Esc cancels.","Выбери тип, затем модель. Esc отменяет выбор."):
            mix?uiText("Move Split and Mixer to change where the paths fork and rejoin. Empty paths pass dry audio.",
                       "Перетаскивай сплит и микшер, чтобы изменить границы. Пустая ветка пропускает исходный звук."):
                uiText("Drag a block onto + to move it. Click + to insert a block or split the signal.",
                       "Перетащи блок на + для перемещения. Нажми + для вставки блока или разделения сигнала.");
        graph::label(g,{12,689,936,35},message.isEmpty()?tip:message,16,message.isEmpty()?colours.muted:colours.signal[0]);
    }
};
}
