#pragma once
#include "GraphBlocks.h"
#include "EffectShelf.h"
#include "UiLanguage.h"
#include "ToneStatus.h"

namespace rift {
// A single view onto the existing two routes. Keeping the graph constrained to
// this topology makes every possible drop valid in existing RIFT projects.
class GraphView final:public juce::Component,private juce::Timer,private GraphBlocks {
    using Box=graph::Box;
    using Point=graph::Point;
    using Graphics=graph::Graphics;
    using String=graph::String;
    using Colour=graph::Colour;
    using Path=graph::Path;
    using Justify=graph::Justify;
    using Button=graph::Button;
    using Control=graph::Control;
    using Combo=juce::ComboBox;
    static constexpr auto quiet=juce::dontSendNotification;
    static constexpr float width=960,height=730;
    struct State {
        ParallelState lanes[2];
        ParallelState& operator[](int lane){return lanes[lane];}
        const ParallelState& operator[](int lane)const{return lanes[lane];}
        bool advanced()const{return lanes[0].route.advanced;}
        bool split()const{return advanced()&&lanes[1].on;}
        // The project keeps the custom order, bypasses and B connection
        // while the engine plays the standard route. Keep those in history,
        // but never put them on the live cable until explicitly recalled.
        bool savedRoute()const{
            const auto& route=lanes[0].route;
            return !advanced()&&(route.order!=Route::standard||route.skipped||lanes[1].on);
        }
        ParallelState activeLane(int l)const{
            auto result=lanes[l];
            if(l==0&&!advanced())result.route={};
            return result;
        }
        static bool same(const ParallelState& l,const ParallelState& r){
            return l.route.pack()==r.route.pack()&&l.head==r.head&&l.values==r.values&&
                   l.on==r.on&&l.solo==r.solo&&l.invert==r.invert&&
                   l.panA==r.panA&&l.panB==r.panB&&l.blend==r.blend;
        }
        bool operator==(const State& other)const{
            return same(lanes[0],other[0])&&same(lanes[1],other[1]);
        }
    };
    struct Slot {
        int lane=-1,index=-1;
        bool valid()const{return lane>=0&&index>=0;}
        bool operator==(Slot s)const{return lane==s.lane&&index==s.index;}
    };
    Processor& proc;
    State state;
    graph::Palette palette;
    Button standard,advanced,split,done,solo[2],invert,undo,redo,reset,back,next,bypass,external;
    Button masterLink,mixer,edit,catalog,shelfSwitch;
    struct PhaserSetting {pedalGuide::Label name;float speed,mix;};
    static constexpr PhaserSetting sweeps[]={
        {{"Slow","Медленно"},.14f,3.2f},{{"Classic","Классика"},.43f,5.f},{{"Pulse","Пульс"},2.1f,5.6f}
    };
    Button sweep[std::size(sweeps)];
    graph::PedalSection pre,post;
    PedalBoard board;
    std::array<graph::EffectCard,pedalGuide::groups> cards;
    int group=-1,cardCount=0;
    bool spares=false,browsing=false;
    Button installed[PedalBoard::capacity];
    int installedCount=0,slotIndices[PedalBoard::capacity]{};
    int boardRev=-1,eqRev=-1,cabVoice=0;
    bool masterOn=false,mixing=false,ru=false,fromShelf=false;
    Control in[2],out[2],pan[2],blend;
    Combo head,voice,cab;
    std::array<Control,11> dials;
    std::array<int,11> ids{};
    std::vector<State> previous,future;
    juce::RangedAudioParameter* gesture=nullptr;
    bool sliding=false,coalesce=false,syncing=false,watching=false;
    int lane=0,block=Route::Amplifier,revision=-1,delaySamples=0;
    bool hasNAM=false,hasIR=false,singleIR=false;
    String namName,irName;
    int speakers[2]={0,1};
    OnlineTone online;
    juce::Image mark=toneLogo(true);
    bool showingCapture()const{return hasNAM&&lane==0&&block==Route::Amplifier;}
    float levels[2]{};
    Slot pressed,target,hover;
    bool dragging=false;
    Point pointer;
    float scale()const{return juce::jmax(.01f,juce::jmin((getWidth()-16.f)/width,(getHeight()-14.f)/height));}
    Point origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Point local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    void place(juce::Component& c,Box b){c.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());}
    static Box patch(){return {0,114,width,292};}
    static Box shelf(){return {0,406,width,99};}
    static Box socket(int side){return graph::centre({side?928.f:32.f,260.f},46,55);}
    Box track(int l)const{
        if(state.split())return {64,152.f+146*l,832,106};
        return {64,176,832,188};
    }
    Box title(int l)const{
        return {65,state.split()?116.f+146*l:128.f,830,36};
    }
    Strip row(int l)const{return Strip(state.activeLane(l));}
    Strip bank()const{return Strip(state.activeLane(lane),false);}
    static Box cell(Box area,int count,int i){
        const float span=area.getWidth()/std::max(1,count);
        return {area.getX()+span*i,area.getY(),span,area.getHeight()};
    }
    Box node(Slot s)const{
        return cell(track(s.lane),row(s.lane).count,s.index).reduced(5,2);
    }
    Box spare(int i)const{return cell({148,412,796,87},bank().count,i).reduced(2,0);}
    Slot hit(Point pt)const{
        for(int l=0;l<=int(state.split());l++)for(int i=0;i<row(l).count;i++)
            if(node({l,i}).expanded(5,2).contains(pt))return {l,i};
        return {};
    }
    int spareHit(Point p)const{
        if(spares)for(int i=0;i<bank().count;i++)if(spare(i).contains(p))return i;
        return -1;
    }
    Slot boundary(Point p)const{
        if(!patch().contains(p))return {};
        const int l=state.split()&&p.y>=260?1:0,n=row(l).count;
        const auto b=track(l);
        return {l,juce::jlimit(0,n,juce::roundToInt((p.x-b.getX())*n/b.getWidth()))};
    }
    int selectedPosition()const{return row(lane).index(block);}
    bool locked(int l,int id)const{
        return l==0&&((id==Route::Amplifier&&hasNAM)||(id==Route::Cabinet&&hasIR));
    }
    bool copyAllowed(Slot to)const{
        if(fromShelf)return !state[to.lane].active(block);
        return to.lane==lane||(!locked(lane,block)&&!locked(to.lane,block)
                               &&!(block==Route::Cabinet&&cabVoice));
    }
    bool connected()const{return state.split()&&delaySamples>=0&&delaySamples<2048;}
    bool live(int l)const{
        if(!connected())return l==0;
        auto& b=state[1];
        return b.solo?b.solo==l+1:l?b.blend>0:b.blend<100;
    }
    State snapshot()const{
        State s;
        s[0].route=proc.route();s[0].head=proc.currentHead();
        for(int i=0;i<rift::count;i++)s[0].values[i]=proc.read(i);
        s[1]=proc.parallel.settings();
        return s;
    }
    void cancel(){
        pressed=target={};
        dragging=fromShelf=false;
        showCards();
        repaint();
    }
    void dismiss(){
        setVisible(false);
        if(dismissed)dismissed();
    }
    void history(const State& old){
        if(previous.size()>=48)previous.erase(previous.begin());
        previous.push_back(old);future.clear();
    }
    void finishGesture(){
        if(gesture)gesture->endChangeGesture();
        gesture=nullptr;coalesce=sliding=false;
    }
    // Send only actual lane A changes as host gestures. All other controls
    // use the existing project state, just like the dedicated parallel panel.
    void publish(const State& s,bool record=true){
        if(s==state||syncing)return;
        if(!s[1].valid()||!s[0].route.valid())return;
        // A preset may have arrived after the last timer tick. Never submit
        // a stale full snapshot for B over the newly loaded settings.
        if(!State::same(state[1],proc.parallel.settings())||
           state[0].route.pack()!=proc.route().pack()){refresh();return;}
        if(record&&!coalesce){history(state);coalesce=sliding;}
        if(!State::same(s[1],state[1])){proc.parallel.configure(s[1]);proc.dirty();}
        for(int i=0;i<rift::count;i++)if(s[0].values[i]!=state[0].values[i]){
            auto* p=proc.pars[i];
            if(p!=gesture)p->beginChangeGesture();
            proc.write(i,s[0].values[i],true);
            if(p!=gesture)p->endChangeGesture();
        }
        if(s[0].head!=state[0].head){
            proc.selectHead(s[0].head);
        }
        if(s[0].route.pack()!=state[0].route.pack())proc.changeRoute(s[0].route);
        state=snapshot();sync();
    }
    void recall(std::vector<State>& from,std::vector<State>& to){
        refresh();
        if(from.empty()||sliding)return;
        auto s=from.back();from.pop_back();to.push_back(state);cancel();publish(s,false);
    }
    void selectRoute(bool custom){
        auto s=state;
        s[0].route.advanced=custom;
        publish(s);
    }
    // A real topology edit creates the first custom route in the same
    // undo step. Cancelling a drag or dropping in place is a no-op.
    void changeTopology(State s){
        if(state.savedRoute()||s==state)return;
        s[0].route.advanced=true;
        publish(s);
    }
    void branch(bool enabled){
        auto s=state;s[1].on=enabled;changeTopology(s);
    }
    bool canToggle()const{
        return !state.savedRoute()||Processor::switchFor(block)>=0;
    }
    void flip(){
        if(!canToggle())return;
        auto s=state;s[lane].toggle(block);
        // Ordinary pedal on/off switches are shared by both routes.
        if(state.savedRoute())publish(s);
        else changeTopology(s);
    }
    void shift(int offset){
        const int pos=selectedPosition();
        if(state.savedRoute()||pos<0||pos+offset<0||pos+offset>=row(lane).count)return;
        auto s=state;
        auto& route=s[lane].route;
        route.move(position(route,block),position(route,row(lane).ids[pos+offset]));
        changeTopology(s);
    }
    void choose(int l,int id){
        browsing=mixing=false;lane=l;block=id;sync();
    }
    void openBlock(int id){
        if(!editBlock||(id<12&&lane!=0&&pedalGuide::byBlock(id)<0))return;
        // Full-screen overlays stack above us. Closing one reveals the
        // selected block and path, without re-opening or rebuilding the map.
        editBlock(lane,id);
    }
    void showCards(){
        const bool show=!dragging||fromShelf;
        catalog.setVisible(show);shelfSwitch.setVisible(show&&!spares&&group<0);
        for(int i=0;i<int(cards.size());++i)cards[i].setVisible(show&&!spares&&i<cardCount);
    }
    void pickCard(int i){
        refresh();
        if(spares||i>=cardCount||dragging)return;
        const auto& e=pedalGuide::entries[cards[i].index];
        if(group<0){mixing=false;browsing=true;group=e.group;sync();return;}
        if(!e.chain()){
            if(addPedal)addPedal(lane,Pedal::Type(e.type));
            return;
        }
        // Keep the block's stored location and controls, including when
        // returning to a saved custom order. An active block is just selected.
        choose(lane,e.block);
        if(!state.activeLane(lane).active(e.block)){
            auto s=state;s[lane].toggle(e.block);publish(s);
        }
    }
    void updateShelf(){
        const bool home=group<0&&!spares;
        catalog.setButtonText(home?uiText("All models","Все модели"):uiText("‹  Types","‹  К типам"));
        catalog.available(!home||bool(editBlock));
        catalog.setTooltip(home?uiText("Browse the complete list","Показать полный список"):uiText("Back to effect types","К типам эффектов"));
        shelfSwitch.setButtonText(uiText("Unused blocks","Не в цепи"));
        shelfSwitch.setTooltip(uiText("Drag an unused block to any slot, including amp, cab and EQ",
                                      "Перетащи снятый блок в любое место. Здесь же усилитель, кабинет и EQ."));
        cardCount=0;
        auto fill=[&](int i){
            const auto& e=pedalGuide::entries[i];
            const auto& model=pedalGuide::model(e);
            auto& card=cards[cardCount++];
            card.index=i;card.family=home;card.lane=lane;card.palette=palette;
            const bool active=!home&&e.chain()&&state.activeLane(lane).active(e.block);
            card.setToggleState(active,quiet);
            card.setComponentID(home?"family"+String(e.group):e.chain()?"path"+String(e.block):"model"+String(e.type));
            card.setButtonText(home?pedalGuide::shortFamily[e.group].text():String(model.name));
            if(home){
                String tip;int count=0;
                for(auto& variant:pedalGuide::entries)if(variant.group==e.group){
                    tip+=(tip.isEmpty()?String():"  /  ")+String(pedalGuide::model(variant).name);
                    ++count;
                }
                card.setTooltip(tip);card.detail=String(count);
            }else{
                auto path=state.split()?uiText("To path ","В ветку ")+(lane?"B":"A"):uiText("To path","В цепь");
                card.detail=e.chain()?(active?uiText("Edit","Настроить")+(state.split()?String(lane?" B":" A"):String()):"+ "+path):
                     uiText("Place…","Куда добавить…");
                if(!e.chain())for(int k=0;k<board.count;k++)if(board.slots[k].type==e.type){
                    card.detail=uiText("+ Add another","+ Ещё одну");break;
                }
                card.setTooltip(e.description.text());
            }
            card.setTitle(card.getButtonText()+" "+card.detail);
            card.repaint();
        };
        if(home){
            for(int id:pedalGuide::shelfOrder)
                for(int i=0;i<pedalGuide::count;i++)if(pedalGuide::entries[i].group==id){fill(i);break;}
        }else if(!spares){
            for(int i=0;i<pedalGuide::count;i++)if(pedalGuide::entries[i].group==group)fill(i);
        }
        for(int i=cardCount;i<int(cards.size());i++)cards[i].setComponentID({});
        showCards();
        installedCount=0;
        if(browsing)for(int i=0;i<board.count;i++){
            const auto& p=board.slots[i];
            if(pedalGuide::entries[pedalGuide::byType(p.type)].group!=group)continue;
            auto& key=installed[installedCount];
            slotIndices[installedCount++]=i;
            const auto side=i<board.split?uiText("Input","Вход"):uiText("Output","Выход");
            const int position=i<board.split?i+1:i-board.split+1;
            key.setButtonText(String(p.model().name)+"  ·  "+side+" "+String(position)+(p.enabled?String():uiText("  (off)","  (выкл)")));
            key.setTooltip(uiText("Edit or replace this pedal","Настроить или заменить эту педаль"));
            key.setVisible(true);
        }
        for(int i=installedCount;i<PedalBoard::capacity;i++)installed[i].setVisible(false);
    }
    void drawFamily(Graphics& g)const{
        using namespace graph;
        const auto& c=palette;
        auto index=cards[0].index;
        for(int i=0;i<cardCount;++i)if(cards[i].isMouseOver()||cards[i].hasKeyboardFocus(false))index=cards[i].index;
        auto& entry=pedalGuide::entries[index];
        auto title=pedalGuide::families[group].text();
        if(installedCount){
            label(g,{20,513,920,37},title+uiText("   /   Edit a pedal already on the board","   /   Настроить педаль в цепи"),20,c.ink,Justify::centredLeft);
            return;
        }
        const auto name=String(pedalGuide::model(entry).name);
        const auto target=entry.chain()?(state.split()?uiText("Path ","Ветка ")+(lane?"B":"A"):uiText("Built-in block","Встроенный блок")):
                                         uiText("Shared pedal","Общая педаль");
        plate(g,{17,521,926,156},c.panel,c.edge,8);
        label(g,{39,530,880,42},title+"   /   "+name+"   ·   "+target,22,c.ink,Justify::centredLeft);
        g.setColour(c.muted);g.setFont(juce::FontOptions(18.f));
        g.drawFittedText(entry.description.text(),{39,573,880,52},Justify::centredLeft,2);
        const auto instruction=entry.chain()?uiText("Select this block to add or edit it on the cable.",
                                            "Выбери блок на карточке выше, чтобы добавить или настроить его."):
                                  uiText("Choose the input or output before you add the pedal.",
                                         "Перед добавлением выбери, где поставить педаль — на входе или на выходе.");
        label(g,{39,632,880,31},instruction,17,c.signal[entry.chain()?lane:0],Justify::centredLeft);
    }
    void drop(Slot to,bool add){
        if(state.savedRoute())return;
        auto s=state;
        auto& dest=s[to.lane];
        const int index=insertion(dest,block,to.index);
        if(to.lane!=lane&&!add)copyBlock(state[lane],dest,block,index);
        else{
            if(add&&!dest.active(block))dest.toggle(block);
            dest.route.move(position(dest.route,block),index);
        }
        changeTopology(s);choose(to.lane,block);
    }
    void refresh(bool force=false){
        auto s=snapshot();
        if(!(state==s)){
            // A preset, another editor or DAW automation supersedes the
            // local history. Undo must never overwrite that external edit.
            cancel();previous.clear();future.clear();
            state=s;force=true;
        }
        const int version=proc.rig.revision.load();
        if(version!=revision){
            auto config=proc.rig.setup();
            hasNAM=config.nam;singleIR=config.singleIR;hasIR=config.dual||singleIR;
            namName=config.files[2].name;irName=config.files[0].name;
            speakers[0]=config.a;speakers[1]=config.b;
            online=proc.rig.currentTone();
            revision=version;force=true;
        }
        if(delaySamples!=proc.getLatencySamples()){delaySamples=proc.getLatencySamples();force=true;}
        if(boardRev!=proc.pedals.revision()){
            boardRev=proc.pedals.revision();
            board=proc.pedals.board();force=true;
        }
        if(eqRev!=proc.masterEq.revision()){
            eqRev=proc.masterEq.revision();masterOn=proc.masterEq.snapshot().enabled;force=true;
        }
        const int speaker=proc.powerStage.snapshot().voice;
        if(cabVoice!=speaker){cabVoice=speaker;force=true;}
        if(ru!=uiRussian()){ru=uiRussian();force=true;}
        if(force)sync();
    }
    void timerCallback()override{
        refresh();
        for(int l=0;l<2;l++){
            float peak=std::max(levels[l]*.81f,proc.parallel.takePeak(l));
            if(peak<.0005f)peak=0;
            if(peak!=levels[l]){
                levels[l]=peak;
                auto b=Box(284.f,title(l).getCentreY()-4,122.f,8.f)*scale();
                repaint(b.translated(origin().x,origin().y).getSmallestIntegerContainer().expanded(2));
            }
        }
    }
    void meter(bool watch){
        if(watching==watch)return;
        proc.parallel.watchMeters(watch);watching=watch;
        if(watch){
            for(int i=0;i<2;i++){proc.parallel.takePeak(i);levels[i]=0;}
            startTimerHz(24);
        }else stopTimer();
    }
    static String controlName(int id){
        if(!uiRussian())return spec[id].name;
        switch(id){
            case gate:return uiText("Gate","Порог");
            case transpose:return uiText("Transpose","Транспозиция");
            case octaveMix:case phaseMix:case chorusMix:case delayMix:case verbMix:return uiText("Mix","Микс");
            case phaseSpeed:case chorusRate:return uiText("Rate","Скорость");
            case fuzzTone:case tone:return uiText("Tone","Тон");
            case level:return uiText("Level","Уровень");
            case gain:case fuzzAmount:return uiText("Gain","Гейн");
            case bass:return uiText("Bass","Низ");
            case mid:return uiText("Mid","Середина");
            case treble:return uiText("Treble","Верх");
            case presence:return uiText("Presence","Присутствие");
            case depth:return uiText("Depth","Глубина");
            case tightness:return uiText("Tight","Плотность");
            case sensitivity:return uiText("Sensitivity","Чувствительность");
            case stringNoise:return uiText("String noise","Шум струн");
            case impact:return uiText("Impact","Атака");
            case mic:return uiText("Ribbon","Ленточный");
            case lowCut:return uiText("Low cut","Срез НЧ");
            case highCut:return uiText("High cut","Срез ВЧ");
            case space:return uiText("Room","Комната");
            case timeMs:return uiText("Time","Время");
            case feedback:return uiText("Feedback","Повторы");
            case decay:return uiText("Decay","Затухание");
            case damp:return uiText("Damping","Демпфирование");
            default:return spec[id].name;
        }
    }
    void sync(){
        juce::ScopedValueSetter<bool> guard(syncing,true);
        if(!state.split()){lane=0;mixing=false;}
        const auto& b=state[1];
        const auto current=state.activeLane(lane);
        const auto editable=!state.savedRoute();
        const bool inspect=!mixing&&!browsing;
        auto t=uiText;
        setTitle(t("Signal chain","Цепь сигнала"));
        auto text=[](Button& button,const String& title){
            button.setButtonText(title);button.setTooltip(title);
        };
        text(standard,t("Standard","Стандартная"));
        text(advanced,state.savedRoute()?t("Custom · saved","Своя · сохранена"):t("Custom","Своя"));
        standard.setToggleState(!state.advanced(),quiet);
        advanced.setToggleState(state.advanced(),quiet);
        standard.setTooltip(t("Use one path in the standard order. Your custom route is kept.",
                              "Одна ветка в стандартном порядке. Свой маршрут сохранится."));
        advanced.setTooltip(t("Use the custom order, bypasses and parallel path, if configured.",
                              "Включить свой порядок, обходы блоков и вторую ветку, если она подключена."));
        text(done,t("←  Main panel","←  К панели"));
        done.setTooltip(t("Return to the main panel (Esc)","Вернуться на главную панель (Esc)"));
        text(split,state.split()?t("Disconnect B","Отключить B"):t("+ Add path","+ Вторая ветка"));
        split.setTooltip(state.split()?t("Keep only A. Your second path is saved.","Оставить только A. Настройки второй ветки сохранятся."):
                             t("Run a second amp in parallel","Подключить второй усилитель параллельно"));
        split.setToggleState(state.split(),quiet);split.available(editable);
        text(undo,t("Undo","Отмена"));text(redo,t("Redo","Повтор"));
        undo.available(!previous.empty());redo.available(!future.empty());
        const int pos=selectedPosition();
        text(back,t("Earlier","Левее"));text(next,t("Later","Правее"));
        back.available(editable&&pos>0);next.available(editable&&pos>=0&&pos+1<row(lane).count);
        reset.available(editable&&current.route.order!=Route::standard);
        text(reset,t("Reset order","Сброс порядка")+(state.split()?(lane?" B":" A"):""));
        text(bypass,current.active(block)?t("Remove","Убрать"):t("Add","Добавить"));
        bypass.available(canToggle());bypass.glow=palette.signal[lane];
        text(edit,t("Open","Открыть")+(ru?String():" "+String(shortNames[block])));
        edit.setToggleState(true,quiet);
        edit.setVisible(inspect&&(lane==0||pedalGuide::byBlock(block)>=0)&&bool(editBlock));
        for(auto* child:{&back,&next,&bypass})child->setVisible(inspect);
        pre.update(board,false,state.split());post.update(board,true,state.split());
        pre.setEnabled(bool(editBlock));post.setEnabled(bool(editBlock));
        updateShelf();
        text(masterLink,t("Master EQ","Мастер EQ"));
        masterLink.setToggleState(masterOn,quiet);
        masterLink.available(bool(editBlock)||bool(editExternal));
        const int mix=juce::roundToInt(b.blend);
        text(mixer,t("Mixer   ","Микшер   ")+String(100-mix)+" / "+String(mix));
        mixer.setToggleState(mixing,quiet);mixer.setVisible(state.split());
        for(int i=0;i<2;i++){
            in[i].setValue(state[i].values[input],quiet);out[i].setValue(state[i].values[output],quiet);
            in[i].setTitle(t("Input","Вход"));out[i].setTitle(t("Output","Выход"));
            pan[i].setTitle(t("Pan","Панорама"));pan[i].setValue(i?b.panB:b.panA,quiet);
            text(solo[i],t("Solo ","Соло ")+(i?"B":"A"));
            solo[i].setToggleState(state.split()&&b.solo==i+1,quiet);
            solo[i].setVisible(state.split());solo[i].available(connected());
            for(auto* c:{&in[i],&out[i],&pan[i]})c->setVisible(mixing);
        }
        text(invert,t("Invert B","Инверсия B"));
        invert.setVisible(mixing);invert.setToggleState(b.invert,quiet);
        blend.setVisible(mixing);blend.setTitle(t("Blend","Баланс"));blend.setValue(b.blend,quiet);
        enable(blend,!b.solo);
        head.setVisible(inspect&&block==Route::Amplifier&&!locked(lane,block));
        voice.setVisible(head.isVisible()&&!singleChannel(current.head));
        cab.setVisible(inspect&&block==Route::Cabinet&&!locked(lane,block)&&!(lane==0&&cabVoice));
        external.setVisible(inspect&&bool(editExternal)&&(block==Route::Equalizer||
            (lane==0&&(block==Route::Amplifier||block==Route::Cabinet))));
        for(int i=0;i<int(std::size(sweeps));++i){
            auto& key=sweep[i];const auto& v=sweeps[i];
            key.setVisible(inspect&&block==Route::Phaser);
            text(key,v.name.text());key.glow=palette.signal[lane];
            key.setTooltip(t("Phaser settings","Настройки фейзера")+" · "+String(v.speed,2)+" Hz  /  "+t("Mix ","Микс ")+String(v.mix,1));
            key.setToggleState(std::abs(current.values[phaseSpeed]-v.speed)<.001f&&
                               std::abs(current.values[phaseMix]-v.mix)<.001f,quiet);
        }
        text(external,block==Route::Equalizer?t("Master","Мастер"):block==Route::Amplifier?t("Models","Модели"):"Dual / IR");
        if(block==Route::Amplifier)external.setTooltip(t("Browse amps, NAM files and TONE3000","Усилители, файлы NAM и TONE3000"));
        head.setSelectedId(current.head+1,quiet);
        if(catalogueIndex(current.head)<0)head.setText(headNames[current.head],quiet);
        voice.setSelectedId(1+int(current.values[channel]),quiet);
        cab.setSelectedId(1+int(current.values[cabType]),quiet);
        const int count=parameterCount(block);
        for(int i=0;i<int(dials.size());i++){
            auto& d=dials[i];
            d.setVisible(inspect&&!showingCapture()&&i<count);
            if(i>=count){ids[i]=-1;continue;}
            const int id=sliderIds[block][i];
            const auto& desc=spec[id];
            if(ids[i]!=id){
                ids[i]=id;

                d.setRange(desc.lo,desc.hi,desc.step);
                d.setDoubleClickReturnValue(true,desc.def);
                d.setNumDecimalPlacesToDisplay(desc.step>=1?0:desc.step<.1f?2:1);
                d.setTextValueSuffix(desc.unit[0]?String(" ")+desc.unit:String());
                d.bipolar=desc.lo<0&&desc.hi>0;
            }
            d.setTitle(controlName(id));
            d.setComponentID(String(lane?"B-":"A-")+desc.key);
            d.tint(palette,lane);
            d.setValue(current.values[id],quiet);
            const bool available=!locked(lane,block)||(block==Route::Cabinet&&(!singleIR||id!=mic));
            enable(d,available&&(id<tightness||singleChannel(current.head)||current.values[channel]==2));
        }
        resized();repaint();
    }
    static void enable(Control& d,bool yes){d.setEnabled(yes);d.setAlpha(yes?1.f:.38f);}
    void button(juce::TextButton& b,const String& id,const String& title,const String& tip,std::function<void()> click){
        b.setComponentID(id);b.setButtonText(title);b.setTooltip(tip);b.onClick=std::move(click);
        b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(b);
    }
    void control(Control& s,int l,int id,int dial=-1){
        // Negative IDs select the two mixer controls or a dynamic dial.
        auto param=[this,id,dial]{return dial>=0?ids[dial]:id;};
        auto which=[this,l,dial]{return dial>=0?lane:l;};
        s.onDragStart=[this,param,which]{
            if(syncing)return;
            finishGesture();sliding=true;
            if(which()==0&&param()>=0){
                gesture=proc.pars[param()];gesture->beginChangeGesture();
            }
        };
        s.onDragEnd=[this]{finishGesture();};
        s.onValueChange=[this,&s,param,which]{
            if(syncing)return;
            auto nextState=state;
            const int i=param(),l=which();
            float n=float(s.getValue());
            if(i>=0)nextState[l].values[i]=n;
            else if(i==-2)(l?nextState[1].panB:nextState[1].panA)=n;
            else if(i==-3)nextState[1].blend=n;
            publish(nextState);
        };
        addAndMakeVisible(s);
        if(dial>=0)return;
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setComponentID(id==-3?"blend":String(l?"B-":"A-")+(id==-2?"pan":spec[id].key));
        if(id==-2){
            s.setTitle("Pan");s.bipolar=true;s.setRange(-100,100,1);s.setDoubleClickReturnValue(true,0);
            s.textFromValueFunction=[](double n){return n==0?String("C"):String(n<0?"L ":"R ")+String(std::abs(int(n)));};
        }else if(id==-3){
            s.setTitle("Blend");s.setRange(0,100,1);s.setDoubleClickReturnValue(true,50);
            s.textFromValueFunction=[](double n){return String(100-int(n))+"% A  /  "+String(int(n))+"% B";};
        }else{
            s.setTitle(spec[id].name);s.setRange(spec[id].lo,spec[id].hi,spec[id].step);
            s.setNumDecimalPlacesToDisplay(1);s.setDoubleClickReturnValue(true,spec[id].def);s.setTextValueSuffix(" dB");
        }
    }
    void combo(Combo& c,const char* id,int param,const char* const* names,int size){
        c.setComponentID(id);c.setJustificationType(Justify::centred);
        for(int i=0;i<size;i++)if(param>=0||catalogueIndex(i)>=0)c.addItem(names[i],i+1);
        c.onChange=[this,&c,param]{
            if(syncing||c.getSelectedId()<=0)return;
            auto s=state;
            if(param<0)s[lane].head=c.getSelectedId()-1;
            else s[lane].values[param]=float(c.getSelectedId()-1);
            publish(s);
        };
        addAndMakeVisible(c);
    }
    void trace(Graphics& g,Point a,Point b,Colour color){
        const float span=(b.x-a.x)*.58f;
        Path p;p.startNewSubPath(a);
        p.cubicTo(a.x+span,a.y,b.x-span,b.y,b.x,b.y);
        g.setColour(color.withAlpha(.12f));graph::stroke(g,p,7.f);
        g.setColour(color);
        graph::stroke(g,p,2.2f);
    }
    void gear(Graphics& g,Box box,int l,int id)const{
        if(l==0&&id==Route::Amplifier&&online.pack){
            g.setOpacity(1.f);
            if(online.cover.isValid())g.drawImage(online.cover,box,juce::RectanglePlacement::centred);
            else graph::hardware(g,box,state[l],id,0,true);
            if(mark.isValid()){
                auto badge=box.withSizeKeepingCentre(juce::jmin(26.f,box.getWidth()),juce::jmin(26.f,box.getHeight()));
                g.setOpacity(1.f);g.drawImage(mark,badge.withRightX(box.getRight()).withBottomY(box.getBottom()),juce::RectanglePlacement::centred);
            }
            return;
        }
        if(l==0&&id==Route::Cabinet&&hasIR){
            const int count=singleIR?1:2;
            for(int i=0;i<count;++i){
                auto area=cell(box,count,i).reduced(1);
                const int choice=speakers[i];
                if(choice!=3){
                    // WAV uses the original fourth selector ID.
                    g.setOpacity(1.f);
                    g.drawImage(CabArt::image(choice>3?choice-1:choice),area,juce::RectanglePlacement::centred);
                    continue;
                }
                const auto ink=palette.signal[i];
                const float size=std::min(area.getWidth(),area.getHeight());
                auto tile=area.withSizeKeepingCentre(size,size*.85f);
                graph::plate(g,tile,palette.panel,ink,4);
                for(int j=0;j<18;j++){
                    const float h=size*(.025f+.28f*std::exp(-.15f*j)*std::abs(std::cos(j*.9f)));
                    const float x=tile.getX()+size*(.07f+.05f*j),cy=tile.getCentreY();
                    g.setColour(ink);g.drawLine(x,cy-h,x,cy+h,size*.027f);
                }
            }
            return;
        }
        graph::hardware(g,box,state[l],id,l?0:cabVoice,locked(l,id));
    }
    String caption(int l,int id)const{
        if(l==0&&id==Route::Amplifier&&online.pack)return "T3K  A"+String(online.architecture);
        if(locked(l,id))return id==Route::Amplifier?"NAM":singleIR?"IR":uiText("Dual cab","Два кабинета");
        if(id==Route::Gate&&state[l].values[gate]<=-89.99f)return uiText("Gate · Off","Гейт · Выкл");
        if(id==Route::Shift&&state[l].values[transpose]==0.f)return uiText("Pitch · 0","Строй · 0");
        return shortNames[id];
    }
    void arrow(Graphics& g,Point p,Colour c,float size=4)const{
        Path mark;
        mark.startNewSubPath(p.x-size*.5f,p.y-size);
        mark.lineTo(p.x+size*.5f,p.y);mark.lineTo(p.x-size*.5f,p.y+size);
        g.setColour(c);graph::stroke(g,mark,2);
    }
    float markerX(int l)const{
        const int n=row(l).count;
        const auto path=track(l);
        return n?path.getX()+path.getWidth()*target.index/n:path.getCentreX();
    }
    void drawLane(Graphics& g,int l){
        using namespace graph;
        const auto& c=palette;
        const auto s=state.activeLane(l);
        const auto ids=row(l);
        const auto colour=c.signal[l];
        const auto wire=live(l)&&state[0].values[power]>.5f?colour:c.edge;
        const auto header=title(l);
        const auto path=track(l);
        const float y=header.getY();
        if(l==lane&&state.split())plate(g,header.withWidth(38).reduced(3),colour,colour,5);
        if(state.split())label(g,{65,y,38,36},l?"B":"A",21,l==lane?c.dark:colour);
        String text=locked(l,Route::Amplifier)?"NAM":String(headNames[s.head])+(singleChannel(s.head)?String():" / "+String(channels[int(s.values[channel])]));
        if(!l&&online.pack)text="TONE3000  /  A"+String(online.architecture);
        if(!s.active(Route::Amplifier))text=uiText("Amp bypassed","Усилитель выкл.");
        label(g,{state.split()?110.f:65.f,y,state.split()?164.f:209.f,36},text,17,c.ink,Justify::centredLeft);
        float db=juce::Decibels::gainToDecibels(levels[l],-60.f);
        for(int i=0;i<24;i++){
            g.setColour(db>i*2.5f-60?(i<22?colour:Colour(0xffff7463)):c.edge);
            g.fillRoundedRectangle(285+5.f*i,y+15,3.8f,6,1);
        }
        if(!live(l))label(g,{440,y,175,36},uiText("Muted","Заглушено"),16,c.muted);
        else if(!l&&online.pack&&s.active(Route::Amplifier))
            label(g,{420,y,310,36},online.model,17,colour,Justify::centredLeft);
        else if(!l&&hasNAM&&s.active(Route::Amplifier))
            label(g,{420,y,310,36},namName,17,colour,Justify::centredLeft);
        else if(l&&delaySamples>0)label(g,{422,y,191,36},"B +"+String(delaySamples)+uiText(" samples"," сэмплов"),16,c.muted);
        const auto cy=path.getCentreY()-10;
        trace(g,socket(0).getCentre(),{path.getX(),cy},wire);
        trace(g,{path.getRight(),cy},socket(1).getCentre(),wire);
        trace(g,{path.getX(),cy},{path.getRight(),cy},wire);
        const bool marker=dragging&&target.lane==l;
        const float step=path.getWidth()/std::max(1,ids.count);
        if(!ids.count)label(g,path.translated(0,14),uiText("Drop effect here","Перетащите эффект сюда"),19,c.muted);
        for(int i=0;i<=ids.count;i++){
            if(!marker||target.index!=i)arrow(g,{path.getX()+step*i,cy},wire);
        }
        for(int i=0;i<ids.count;i++){
            const int id=ids.ids[i];const Slot slot{l,i};
            auto b=node(slot);
            if(marker&&(target.index==i||target.index==i+1))b=b.translated(target.index==i?5.f:-5.f,0);
            const bool picked=dragging&&!fromShelf&&slot==pressed;
            const bool selected=!mixing&&!browsing&&l==lane&&id==block;
            const auto card=b.withSizeKeepingCentre(std::min(123.f,b.getWidth()),b.getHeight()-4);
            Graphics::ScopedSaveState save(g);
            if(picked)g.beginTransparencyLayer(.3f);
            if(selected||(!dragging&&slot==hover)){
                auto line=selected?colour:c.muted;
                plate(g,card,line.withAlpha(.08f),line.withAlpha(.66f),8,1.4f);
            }
            auto art=card.withTrimmedBottom(state.split()?22.f:30.f).reduced(4,state.split()?4.f:8.f);
            gear(g,art,l,id);
            label(g,card.withTop(art.getBottom()),caption(l,id),state.split()?16.f:19.f,selected?colour:c.ink);
            if(picked)g.endTransparencyLayer();
        }
        if(marker){
            const auto x=markerX(l);
            const auto ink=copyAllowed(target)?colour:Colour(0xffff7959);
            g.setColour(ink);
            g.fillRoundedRectangle(x-2,path.getY()+7,4,path.getHeight()-14,2);
            for(float v:{path.getY()+7,path.getBottom()-7})g.fillRoundedRectangle(x-7,v-2,14,4,2);
        }
    }
    void drawGraph(Graphics& g){
        using namespace graph;
        const auto& c=palette;
        g.setColour(c.dark);g.fillRect(patch());
        g.setColour(c.edge.withAlpha(.44f));
        const auto clip=g.getClipBounds().expanded(3);
        for(int y=120;y<405;y+=14)for(int x=20;x<954;x+=14)
            if(clip.contains(x,y))g.fillEllipse(x,y,1.6f,1.6f);
        for(int l=0;l<=int(state.split());l++)drawLane(g,l);
        for(int i=0;i<2;i++){
            const auto p=socket(i).getCentre();
            const auto color=c.signal[0];
            g.setColour(c.dark);g.fillEllipse(centre(p,37,37));
            g.setColour(color);g.drawEllipse(centre(p,34,34),2);
            g.setColour(c.edge);g.drawEllipse(centre(p,25,25),3.2f);
            arrow(g,p,color,5);
            auto tag=centre(p.translated(i?7.f:-7.f,33),42,20);
            g.setColour(c.dark);g.fillRoundedRectangle(tag,5);
            label(g,tag,i?"OUT":"IN",16,c.ink);
        }
        const auto colour=c.signal[lane];
        g.setColour(c.panel);g.fillRect(shelf());
        if(dragging&&!fromShelf){
            bool over=shelf().contains(pointer);
            plate(g,shelf().reduced(15,9),over?colour.withAlpha(.17f):c.dark,over?colour:c.edge,8,2);
            label(g,shelf(),uiText("Drop to remove from path","Отпустите, чтобы убрать из цепочки"),19,over?colour:c.ink);
        }else if(spares){
            label(g,{13,458,127,39},uiText("Drag to path","Тяни в цепь"),17,colour);
            const auto spareIds=bank();
            if(!spareIds.count)label(g,{148,412,796,87},uiText("All blocks in use","Все блоки в цепи"),17,c.muted);
            for(int i=0;i<spareIds.count;i++){
                auto b=spare(i);
                int id=spareIds.ids[i];
                if(block==id||(!dragging&&hover==Slot{2,i}))
                    plate(g,b.withSizeKeepingCentre(std::min(104.f,b.getWidth()),b.getHeight()),c.raised,c.edge,7);
                gear(g,b.withTrimmedBottom(23).reduced(3,4),lane,id);
                label(g,b.removeFromBottom(24),"+ "+caption(lane,id),16,c.ink);
            }
        }
        if(group>=0&&!dragging)
            label(g,{13,458,127,39},pedalGuide::shortFamily[group].text(),18,colour);
        if(dragging){
            // The marker is snapped to a gap and may be far from the
            // pointer on short paths. Put the ghost on the free side.
            const float edge=target.valid()?markerX(target.lane):pointer.x;
            const bool right=pointer.x<=95||(pointer.x<width-95&&pointer.x>=edge);
            auto at=pointer.translated(right?55.f:-55.f,-15);
            at.y=juce::jlimit(160.f,456.f,at.y);
            auto ghost=centre(at,76,80);
            g.beginTransparencyLayer(.88f);
            plate(g,ghost,c.panel,colour,7);
            gear(g,ghost.reduced(7),lane,block);
            g.endTransparencyLayer();
        }
    }
    String hint()const{
        auto t=uiText;
        if(state.savedRoute())return t("Select Custom to restore your saved route and edit the order or second path.",
                                       "Выбери «Своя», чтобы вернуть сохранённый маршрут и менять порядок блоков или ветку B.");
        if(dragging&&target.valid()){
            if(!copyAllowed(target))return fromShelf?t("Already on this path","Уже в этой цепочке"):
                t("NAM, IR and custom cabs are available only in A","NAM, IR и расширенные кабинеты доступны только в A");
            const auto old=row(target.lane).index(block);
            const auto pos=target.index-int(old>=0&&old<target.index);
            if(target.lane==lane&&!fromShelf&&pos==old)return t("Current position","Текущая позиция");
            String action=fromShelf?t("Add ","Добавить "):lane==target.lane?t("Move ","Переместить "):
                old<0?t("Copy ","Копировать "):t("Replace ","Заменить ");
            return action+caption(lane,block)+(state.split()?(target.lane?"    /    B    /    ":"    /    A    /    "):"    /    ")+String(pos+1);
        }
        if(dragging)return t("Drop on the cable or press Esc to cancel","Перетащите на линию сигнала. Esc для отмены");
        if(state[0].values[power]<.5f)return t("RIFT power is off","RIFT выключен");
        if(state.split()&&!connected())return t("Latency outside mixer range. Only A is audible.","Задержка вне диапазона микшера. Звучит только A.");
        if(spares)return t("Click to add or drag a block to its place on the cable.",
                          "Нажми для добавления или перетащи блок на нужное место в цепи.");
        if(group>=0)return state.split()?t("Path blocks affect only the selected path. Input and output pedals affect both.",
                            "Блоки ветки работают только в ней. Педали на входе и выходе общие для обеих веток."):
                            t("Drag a path block to reorder it. Input and output pedals sit before and after the path.",
                            "Блоки в цепи можно перетаскивать. Входные педали звучат до цепи, выходные — после.");
        if(mixing)return t("Select a block to edit it. Disconnect B keeps its settings for later.",
                           "Нажми на блок для настройки. При отключении B настройки сохраняются.");
        if(state.split())return t("Click to edit here. Drag across paths to copy or replace a block.",
                                  "Клик для настройки здесь. Перетащи блок в другую ветку для копирования или замены.");
        if(!state.advanced())return t("Pick a type below the path to see its models. Drag blocks on the cable to change their order.",
                                        "Выбери тип эффекта под цепью, чтобы увидеть модели. Блоки на линии можно перетаскивать.");
        return t("Click to adjust. Double-click to open. Drag down to remove a block from the path.",
                 "Нажми для настройки. Двойной клик откроет редактор. Перетащи блок вниз, чтобы убрать его из ветки.");
    }
public:
    std::function<void()> dismissed;
    std::function<void(int,int)> editBlock;
    std::function<void(int)> editExternal;
    std::function<void(int,Pedal::Type)> addPedal;
    std::function<void(int,int)> editPedal;
    void changeB(int id,const std::function<void(ParallelState&)>& change){
        refresh();
        if(!state.split()||pedalGuide::byBlock(id)<0)return;
        auto nextState=state;
        change(nextState[1]);
        publish(nextState);
    }
    explicit GraphView(Processor& p):proc(p){
        setComponentID("graphView");setTitle("Signal graph");setWantsKeyboardFocus(true);
        ids.fill(-1);
        button(standard,"standard","Standard","",[this]{selectRoute(false);});
        button(advanced,"advanced","Custom","",[this]{selectRoute(true);});
        button(pre,"pre","Pre","",[this]{openBlock(12);});
        button(post,"post","Post","",[this]{openBlock(13);});
        button(catalog,"catalog","All models","",[this]{
            if(group<0&&!spares){openBlock(15);return;}
            browsing=spares=false;group=-1;sync();
        });
        button(shelfSwitch,"spares","Off blocks","",[this]{spares=true;group=-1;sync();});
        for(int i=0;i<int(cards.size());i++){
            button(cards[i],"","","",[this,i]{pickCard(i);});
            cards[i].onStateChange=[this]{if(browsing)repaint();};
        }
        for(int i=0;i<PedalBoard::capacity;i++)
            button(installed[i],"installed"+String(i),"","",[this,i]{
                if(boardRev!=proc.pedals.revision()){refresh();return;}
                if(editPedal&&i<installedCount)editPedal(lane,slotIndices[i]);
            });
        for(int i=0;i<int(std::size(sweeps));++i)
            button(sweep[i],"sweep"+String(i),"","",[this,i]{
                refresh();
                if(block!=Route::Phaser||mixing)return;
                auto s=state;s[lane].values[phaseSpeed]=sweeps[i].speed;s[lane].values[phaseMix]=sweeps[i].mix;
                publish(s);
            });
        button(masterLink,"master","Master","",[this]{
            if(editBlock)openBlock(14);
            else if(editExternal)editExternal(3);
        });
        button(edit,"edit","Edit","",[this]{openBlock(block);});
        button(mixer,"mixer","Mixer","",[this]{browsing=false;group=-1;mixing=!mixing;sync();});
        button(split,"split","Add path","Add or disconnect a parallel path", [this]{browsing=false;group=-1;branch(!state.split());mixing=state.split();sync();});
        button(done,"done","Done","Close the graph (Esc)",[this]{dismiss();});
        button(undo,"undo","Undo","Undo the last graph edit",[this]{recall(previous,future);});
        button(redo,"redo","Redo","Redo the last graph edit",[this]{recall(future,previous);});
        button(invert,"invert","Invert B","Reverse B polarity",[this]{auto s=state;s[1].invert=!s[1].invert;publish(s);});
        button(reset,"reset","Reset order","Restore the selected lane's original block order",[this]{
            auto s=state;s[lane].route.order=Route::standard;publish(s);
        });
        button(back,"earlier","Earlier","Move one slot left",[this]{shift(-1);});
        button(next,"later","Later","Move one slot right",[this]{shift(1);});
        button(bypass,"bypass","Bypass","Toggle the selected block (Space)",[this]{flip();});
        button(external,"external","NAM","Open the external file editor",[this]{
            if(editExternal)editExternal(block==Route::Equalizer?3:block==Route::Amplifier?0:1);
        });
        for(int i=0;i<2;i++){
            button(solo[i],i?"soloB":"soloA",i?"Solo B":"Solo A","Listen to one lane",[this,i]{
                auto s=state;s[1].solo=s[1].solo==i+1?0:i+1;publish(s);
            });
            control(in[i],i,input);control(out[i],i,output);control(pan[i],i,-2);
        }
        control(blend,1,-3);
        for(int i=0;i<int(dials.size());i++)control(dials[i],0,-1,i);
        combo(head,"head",-1,headNames,headCount);
        combo(voice,"channel",channel,channels,3);
        combo(cab,"cabinet",cabType,cabs,3);
        applyTheme(proc.palette());refresh(true);
    }
    ~GraphView()override{meter(false);finishGesture();}
    void open(){
        cancel();refresh(true);
        // A preset loaded while the map was closed can remove the last
        // selection. Do not show orphaned controls under a different rig.
        if(!isVisible()&&!mixing&&selectedPosition()<0){
            auto path=row(lane);
            if(path.count)choose(lane,path.index(Route::Amplifier)>=0?Route::Amplifier:path.ids[0]);
        }
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{
        meter(isVisible());
        if(!isVisible()){group=-1;browsing=spares=false;cancel();finishGesture();}
    }
    void applyTheme(const Theme& theme){
        palette.set(theme);
        pre.palette=post.palette=palette;
        for(auto& card:cards)card.palette=palette;
        for(auto* child:getChildren())if(auto* b=dynamic_cast<Button*>(child)){
            b->palette=palette;
            b->glow=palette.signal[b==&split||b==&solo[1]||b==&invert];
        }
        for(auto* c:{&head,&voice,&cab}){
            c->setColour(Combo::backgroundColourId,palette.dark);
            c->setColour(Combo::textColourId,palette.ink);
            c->setColour(Combo::arrowColourId,palette.signal[0]);
            c->setColour(Combo::outlineColourId,palette.edge);
        }
        for(int i=0;i<2;i++){
            in[i].tint(palette,i);out[i].tint(palette,i);pan[i].tint(palette,i);
        }
        for(auto& d:dials)d.tint(palette,lane);
        blend.tint(palette,1);repaint();
    }
    void resized()override{
        place(done,{15,10,146,40});
        place(standard,{314,10,135,40});place(advanced,{453,10,151,40});
        place(undo,{634,11,79,38});place(redo,{719,11,79,38});place(reset,{804,11,141,38});
        // Keep the action on the path it affects. The mixer is absent on a
        // single path and there is no hidden drag target at the input.
        place(split,state.split()?Box(625,title(1).getY()+1,169,33):Box(742,title(0).getY(),170,36));
        place(pre,{15,63,255,48});place(mixer,{298,67,193,38});place(post,{519,63,255,48});
        place(masterLink,{802,67,143,38});
        place(catalog,{13,414,127,39});place(shelfSwitch,{13,458,127,39});
        for(int i=0;i<installedCount;i++)
            place(installed[i],{17.f+232*(i%4),553.f+45*(i/4),227,41});
        for(int i=0;i<cardCount;i++)place(cards[i],cell({148,413,799,84},cardCount,i).reduced(2,0));
        for(int i=0;i<2;i++){
            const float x=48+468.f*i;
            place(in[i],{x,595,131,54});place(out[i],{x+142,595,134,54});place(pan[i],{x+287,595,133,54});
            place(solo[i],{809,title(i).getY()+1,86,33});
        }
        place(blend,{544,515,372,56});place(invert,{340,524,152,38});
        for(int i=0;i<int(std::size(sweeps));++i)place(sweep[i],{207.f+109*i,516,104,37});
        place(head,{207,516,111,37});place(voice,{323,516,94,37});
        place(cab,{207,516,210,37});place(external,{422,516,106,37});
        place(back,{538,516,83,37});place(next,{626,516,83,37});place(bypass,{714,516,89,37});place(edit,{808,516,138,37});
        const int n=parameterCount(block);
        const int rows=n>6?2:1,cols=(n+rows-1)/rows;
        const float w=std::min(185.f,925.f/cols),h=135.f/rows;
        for(int i=0;i<n;i++){
            const int row=i/cols,count=std::min(cols,n-row*cols);
            place(dials[i],Box(480+(i%cols-count*.5f)*w,559+row*h,w,h).reduced(3,1));
        }
    }
    void paint(Graphics& g)override{
        using namespace graph;
        const auto& c=palette;
        g.fillAll(c.base);
        g.addTransform(juce::AffineTransform::scale(scale()).translated(origin().x,origin().y));
        label(g,{168,10,138,40},uiText("Signal chain","Цепь сигнала"),21,c.ink);
        if(!state.split())label(g,{298,67,193,38},uiText("Main path","Основная ветка"),18,c.signal[0]);
        for(float x:{284.f,505.f,788.f})arrow(g,{x,86},c.muted);
        g.setColour(c.edge);
        g.drawLine(619,15,619,45);
        drawGraph(g);
        g.setColour(c.edge);
        for(float y:{59.f,114.f,406.f,505.f,694.f})g.drawLine(1,y,width-1,y);
        if(browsing)drawFamily(g);
        else if(mixing){
            label(g,{28,518,200,53},uiText("Mixer","Микшер"),26,c.ink,Justify::centredLeft);
            for(int i=0;i<2;i++){
                auto box=Box(16+468.f*i,599,28,40);
                label(g,box,i?"B":"A",24,c.signal[i]);
            }
        }else{
            const auto colour=c.signal[lane];
            if(state.split()){
                plate(g,{17,518,32,32},colour,colour,6);
                label(g,{17,518,32,32},lane?"B":"A",21,c.dark);
            }
            static constexpr const char* namesRu[]={"Шумовой гейт","Транспозиция","Октавер","Фейзер","Фузз","Овердрайв",
                                                    "Усилитель","Кабинет","Графический EQ","Хорус","Дилей","Ревербератор"};
            label(g,{state.split()?61.f:19.f,514,state.split()?141.f:183.f,42},
                  uiText(names[block],namesRu[block]),19,c.ink,Justify::centredLeft);
            if(showingCapture()){
                label(g,{207,516,210,37},online.pack?"TONE3000   /   A"+String(online.architecture):uiText("Local NAM","Локальный NAM"),18,colour);
                plate(g,{17,562,926,122},c.panel,c.edge,8);
                gear(g,{32,573,99,99},0,Route::Amplifier);
                if(online.pack){
                    label(g,{153,569,770,33},online.title,22,c.ink,Justify::centredLeft);
                    label(g,{153,602,770,34},online.model,22,colour,Justify::centredLeft);
                    label(g,{153,638,770,32},"@"+online.creator+"     /     "+online.gear+"     /     NAM     /     "+
                          uiText("Session only","Только на время сессии"),17,c.muted,Justify::centredLeft);
                }else{
                    label(g,{153,587,770,35},namName,22,colour,Justify::centredLeft);
                    label(g,{153,625,770,30},uiText("Choose Models to switch captures or select a built-in amp.",
                          "Нажми «Модели», чтобы сменить модель или выбрать встроенный усилитель."),17,c.muted,Justify::centredLeft);
                }
            }else if(locked(lane,block)){
                label(g,{207,516,210,37},singleIR?irName:uiText("Dual cab","Два кабинета"),18,colour);
            }
            else if(block==Route::Cabinet&&!lane&&cabVoice)
                label(g,{207,516,210,37},PowerSettings::voices[cabVoice],18,colour);
        }
        label(g,{20,695,920,34},dragging?uiText("Esc to cancel","Esc для отмены"):hint(),
              16.5f,c.muted,Justify::centred,false);
    }
    void paintOverChildren(Graphics& g)override{
        if(!dragging)return;
        g.addTransform(juce::AffineTransform::scale(scale()).translated(origin().x,origin().y));
        const auto color=target.valid()&&!copyAllowed(target)?Colour(0xffff7959):palette.signal[target.lane==1];
        graph::plate(g,{79,64,802,45},palette.dark,color,7);
        graph::label(g,{90,65,780,42},hint(),19,color);
    }
    void mouseMove(const juce::MouseEvent& e)override{
        const auto p=local(e);const int bankItem=spareHit(p);
        const auto s=bankItem>=0?Slot{2,bankItem}:hit(p);
        if(!(s==hover)){hover=s;repaint();}
        setMouseCursor(title(0).contains(p)||(state.split()&&title(1).contains(p))||(s.valid()&&state.savedRoute())?
                       juce::MouseCursor::PointingHandCursor:s.valid()?juce::MouseCursor::DraggingHandCursor:
                       juce::MouseCursor::NormalCursor);
    }
    void mouseExit(const juce::MouseEvent&)override{hover={};repaint();}
    void focusLost(FocusChangeType)override{
        if(pressed.valid())cancel();
    }
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        refresh();cancel();
        pointer=local(e);
        for(int l=0;l<=int(state.split());l++)if(title(l).contains(pointer)){
            if(browsing){lane=l;sync();return;}
            const auto ids=row(l);
            choose(l,ids.index(block)>=0||!ids.count?block:ids.ids[0]);return;
        }
        const int idx=spareHit(pointer);
        if(idx>=0){
            fromShelf=true;pressed={lane,idx};choose(lane,bank().ids[idx]);return;
        }
        pressed=hit(pointer);
        if(pressed.valid())choose(pressed.lane,row(pressed.lane).ids[pressed.index]);
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(!pressed.valid())return;
        if(!dragging&&e.getDistanceFromDragStart()<(e.source.isTouch()?8:4))return;
        if(state.savedRoute()){cancel();return;}
        dragging=true;showCards();pointer=local(e);target=boundary(pointer);repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        refresh();
        auto p=local(e);
        if(!pressed.valid())return;
        const bool add=fromShelf;
        const auto to=boundary(p);
        const bool remove=!add&&dragging&&shelf().contains(p);
        const bool move=dragging&&to.valid()&&copyAllowed(to);
        const bool click=!dragging&&(add?spareHit(p)==pressed.index:hit(p)==pressed);
        cancel();
        if(remove)flip();
        else if(move)drop(to,add);
        else if(click&&add){
            if(state.savedRoute())flip();
            else drop({lane,row(lane).count},true);
        }
        else if(click&&e.getNumberOfClicks()==2&&!e.mods.isPopupMenu())openBlock(block);
        else if(click&&!spares){
            int id=pedalGuide::byBlock(block);
            group=id<0?-1:pedalGuide::entries[id].group;
            sync();
        }
    }
    bool keyPressed(const juce::KeyPress& k)override{
        using K=juce::KeyPress;
        if(k==K::escapeKey){
            if(pressed.valid())cancel();
            else if(mixing){mixing=false;sync();}
            else if(group>=0||spares){group=-1;browsing=spares=false;sync();}
            else dismiss();
            return true;
        }
        if(pressed.valid()||sliding)return false;
        if(k.getModifiers().isCommandDown()&&(k.getKeyCode()=='Z'||k.getKeyCode()=='z')){
            if(k.getModifiers().isShiftDown())recall(future,previous);
            else recall(previous,future);
            return true;
        }
        if(browsing&&(k==K::returnKey||k==K::spaceKey))return false;
        if(k==K::returnKey&&(lane==0||pedalGuide::byBlock(block)>=0)&&editBlock){openBlock(block);return true;}
        if(k==K::spaceKey){
            // Standalone constructs Processor directly (Undefined). In a
            // plug-in, leave the transport shortcut to the host.
            if(proc.wrapperType!=Processor::wrapperType_Undefined&&
               proc.wrapperType!=Processor::wrapperType_Standalone)return false;
            if(mixing||!canToggle())return false;
            flip();return true;
        }
        if(k==K::upKey||k==K::downKey){
            int l=k==K::upKey?0:1;
            if(l&&!state.split())return false;
            if(browsing){lane=l;sync();return true;}
            auto ids=row(l);choose(l,ids.count?ids.ids[juce::jlimit(0,ids.count-1,selectedPosition())]:block);
            return true;
        }
        if(k.getKeyCode()==K::leftKey||k.getKeyCode()==K::rightKey){
            if(browsing)return false;
            int d=k.getKeyCode()==K::leftKey?-1:1;
            if(k.getModifiers().isShiftDown())shift(d);
            else if(auto ids=row(lane);ids.count)choose(lane,ids.ids[juce::jlimit(0,ids.count-1,selectedPosition()+d)]);
            return true;
        }
        return false;
    }
};
}
