#pragma once
#include "ToneClient.h"
#include "ToneStatus.h"
namespace rift {
// Only the chain owns a pending edit. The browser owns one shared sign-in
// and delivers the selected preview to that edit after a successful download.
struct ToneDestination {
    int existing=-1;
    bool replace=false;
    String label;
    std::function<String(const RigFile&)> apply;
    explicit operator bool()const{return bool(apply);}
};

class ToneView final : public Component,private Timer,private Thread {
    Processor& proc;
    t3k::Client client;
    ToneDestination destination;
    t3k::Job job;
    t3k::Result result;
    std::atomic<bool> ready{false};
    bool busy=false,connected=false,cancelPending=false,cancellingLogin=false;
    double pollTime=0;
    int page=1,pages=1,selected=-1;
    Image logo=toneLogo(),avatar;
    String code,notice,user;
    Colour accent{0xffffa448};
    std::vector<t3k::Pack> packs;
    TextEditor key,query,filter,description;
    std::vector<t3k::Capture> variants;
    OnlineTone current;
    int listArchitecture=1,requested=1,revision=-1;
    bool empty=false,bothEmpty=false,fromBookmark=false,direct=false;
    String bypass;
    bool cabinetOn=false;
    int arch()const{return architecture.getSelectedId();}
    int64 ref()const{return detail()?(int64(packs[size_t(selected)].id)<<2)|arch():0;}
    bool matches(int i)const{
        return detail()&&current.reference()==ref()&&isPositiveAndBelow(i,int(variants.size()))
            &&current.key==variants[size_t(i)].key;
    }
    bool loaded()const{return matches(models.getSelectedId()-1);}
    void filterModels(bool fresh=false){
        const auto text=filter.getText().trim();
        int choice=fresh?0:models.getSelectedId();
        models.clear(dontSendNotification);
        for(int i=0;i<int(variants.size());++i){
            auto& m=variants[size_t(i)];
            const auto label=m.size.isEmpty()?m.name:m.name+"   /   "+m.size;
            if(text.isNotEmpty()&&!label.containsIgnoreCase(text))continue;
            models.addItem(label,i+1);
            if(fresh&&matches(i))choice=i+1;
        }
        if(models.getNumItems()){
            const auto n=models.indexOfItemId(choice);
            models.setSelectedItemIndex(jmax(0,n),dontSendNotification);
        }
        notice.clear();
        resized();repaint();
    }
    TextButton close{"Done"},login{"Connect"},activate{"Open activation page"},site{"Browse TONE3000"},
               logout{"Sign out"},search{"Search"},back{"Back"},prev{"Previous"},next{"Next"},load{"Load model"},settings{"Get client ID"};
    TextButton pin{"Pin pack"},recall{"Pinned pack"};
    TextButton recover{"Recover"},play{"Go to Amp"};
    ComboBox category,architecture,models;
    static void artwork(Graphics& g,Rectangle<int> r,const Image& img,String label,bool portrait){
        g.setColour(portrait?Colour(0xff51473f):Colour(0xff161412));
        g.fillRoundedRectangle(r.toFloat(),5.f);
        if(img.isValid()){g.setOpacity(1.f);g.drawImageWithin(img,r.getX(),r.getY(),r.getWidth(),r.getHeight(),RectanglePlacement::centred);return;}
        g.setColour(Colour(0xffe6ae7d));
        if(portrait){
            g.setFont(FontOptions(.78f*r.getHeight(),Font::bold));
            g.drawText(label.substring(0,1).toUpperCase(),r,Justification::centred);
        }else{
            const float size=float(r.getWidth()),x=float(r.getCentreX()),y=float(r.getCentreY());
            for(int i=-4;i<=4;++i){
                const float amplitude=size*(.05f+.22f*std::abs(std::cos(i*1.14f+label.length()*.38f)));
                g.drawVerticalLine(int(x+size*.078f*i),y-amplitude,y+amplitude);
            }
        }
    }
    class Row final:public Button {
    public:
        t3k::Pack pack;
        Row():Button("Tone"){}
        void paintButton(Graphics& g,bool over,bool down)override{
            auto b=getLocalBounds();
            g.setColour(Colour(down?0xff43372f:over?0xff332d28:0xff262523));
            g.fillRoundedRectangle(b.toFloat(),7.f);
            artwork(g,{8,7,48,48},pack.cover,pack.title,false);
            artwork(g,{68,35,18,18},pack.portrait,pack.creator,true);
            g.setColour(Colour(0xfff9eee2));g.setFont(FontOptions(18.f,Font::bold));
            g.drawText(pack.title,68,5,390,28,Justification::centredLeft);
            g.setColour(Colour(0xffc7bcb3));g.setFont(FontOptions(15.f));
            g.drawText("@"+pack.creator,92,32,287,23,Justification::centredLeft);
            g.drawText(pack.gear+"   /   "+pack.format.toUpperCase()+"   >",447,6,191,26,Justification::centredRight);
            String availability;
            if(pack.a1==0&&pack.a2>0)availability="A2   /   ";
            else if(pack.a2==0&&pack.a1>0)availability="A1   /   ";
            g.drawText(availability+pack.license,411,32,227,23,Justification::centredRight);
        }
    };
    Row rows[4];
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(700,528);}
    bool detail()const{return isPositiveAndBelow(selected,int(packs.size()));}
    void run()override{
        result=client.perform(job);
        ready.store(true,std::memory_order_release);
    }
    void request(t3k::Action type,bool autoSelect=false,int64 packRef=0){
        if(busy)return;
        job={type,type==t3k::Login?key.getText():query.getText().trim(),category.getSelectedItemIndex(),
             page,detail()?packs[size_t(selected)].id:0,arch(),models.getSelectedId()-1,autoSelect};
        if(type==t3k::Pinned){
            const auto ref=packRef?packRef:proc.toneBookmark.load();
            job.toneId=int(ref>>2);job.architecture=int(ref&3);
            requested=job.architecture;
        }
        if(type==t3k::Login)key.clear();
        if(type==t3k::List){selected=-1;packs.clear();}
        if(type==t3k::Variants){
            empty=false;variants.clear();filter.setText({},false);models.clear(dontSendNotification);
        }
        notice=type==t3k::Poll?uiText("Waiting for confirmation...","Ожидание подтверждения..."):
               type==t3k::Download?uiText("Loading the selected model...","Загрузка выбранной модели..."):
               type==t3k::Variants?uiText("Checking available models...","Проверка доступных моделей..."):
               uiText("Connecting to TONE3000...","Подключение к TONE3000...");
        ready=false;busy=true;pollTime=0;
        if(!startThread()){job={};busy=false;notice=uiText("Could not start the network worker.","Не удалось запустить сетевое подключение.");}
        resized();repaint();
    }
    void refreshList(){page=1;request(t3k::List);}
    void openPack(int i,bool bookmarked=false){
        selected=i;fromBookmark=bookmarked;listArchitecture=arch();
        if(!bookmarked)requested=listArchitecture;
        auto& p=packs[size_t(i)];
        const int count=requested==1?p.a1:p.a2,other=requested==1?p.a2:p.a1;
        const int choice=count==0&&other>0?3-requested:requested;
        architecture.setSelectedId(choice,dontSendNotification);
        description.setText(p.details.isEmpty()?uiText("No description from the creator.","Автор не добавил описание."):p.details,false);
        description.setCaretPosition(0);
        description.scrollEditorToPositionCaret(10,12);
        request(t3k::Variants,true);
    }
    void updateTone(){
        const int slot=destination?destination.existing:0;
        auto& source=proc.source(jmax(0,slot));
        const auto stamp=source.revision.load();
        const auto off=destination?String():toneBypass(proc);
        const auto cab=proc.enabledBlock(Route::Cabinet);
        if(stamp==revision&&off==bypass&&cabinetOn==cab)return;
        if(stamp!=revision)current=slot<0?OnlineTone{}:source.currentTone();
        revision=stamp;bypass=off;cabinetOn=cab;
        resized();repaint();
    }
    void clearPreview(){
        // A preview can live on any amp, including an unused slot after a
        // deletion. Leave local files, cabinets and unrelated blocks alone.
        auto graph=proc.matrix.snapshot();
        bool changed=false;
        for(int slot=0;slot<Flow::maxBanks;slot++){
            auto& source=proc.source(slot);
            auto s=source.setup();
            if(!s.files[2].online)continue;
            s.files[2]={};s.nam=false;
            if(!source.configure(s))continue;
            const int i=graph.find(FlowNode::Native,slot,Route::Amplifier);
            if(i>=0&&graph.nodes[i].external){graph.nodes[i].external=false;changed=true;}
        }
        if(changed)proc.matrix.set(graph);
        proc.dirty();
    }
    void finish(t3k::Result r,bool automatic){
        const auto wasConnected=connected;
        busy=false;connected=r.connected;code=r.code;user=r.user;avatar=r.avatar;
        notice=r.error;
        if(cancelPending){
            cancelPending=false;
            if(r.action==t3k::Login||r.action==t3k::Poll){cancelLogin();return;}
            if(r.action==t3k::Download&&connected){notice=uiText("Load cancelled.","Загрузка отменена.");resized();repaint();return;}
        }
        if(!connected){
            // A new editor can inherit a playing preview without an account session.
            // Cancelling device authorization must only discard the temporary code.
            const bool signOut=r.action==t3k::Logout&&!cancellingLogin;
            variants.clear();description.setText({},false);
            if((signOut||wasConnected)&&onSignOut)onSignOut();
            packs.clear();selected=-1;models.clear(dontSendNotification);
            for(auto& row:rows)row.pack={};
            if(code.isNotEmpty()){
                pollTime=Time::getMillisecondCounterHiRes()+1000.*r.seconds;
                notice=uiText("Waiting for confirmation in the browser...","Ожидание подтверждения в браузере...");
            }
            if(r.action==t3k::Logout){
                if(signOut){
                    clearPreview();query.clear();filter.clear();key.clear();category.setSelectedId(1,dontSendNotification);
                    notice=uiText("Signed out. Online preview cleared.","Выход выполнен. Онлайн-модель выгружена.");
                }else notice=uiText("Sign-in cancelled. Current model unchanged.","Подключение отменено. Текущая модель сохранена.");
                cancellingLogin=false;
            }
        }else if(r.error.isEmpty()){
            if(r.action==t3k::Pinned&&r.packs.size()==1){
                packs=std::move(r.packs);openPack(0,true);return;
            }
            if(r.action==t3k::Poll||r.action==t3k::List){
                packs=std::move(r.packs);selected=-1;pages=r.pages;
                if(packs.empty())notice=uiText("No results. Try another query, category or NAM architecture.","Ничего не найдено. Измени запрос, раздел или архитектуру NAM.");
                else if(!current.pack&&!destination)notice=uiText("Select a pack to view its models. Choose Load model to download.",
                                                     "Открой набор, выбери модель и нажми «Загрузить».");
            }else if(r.action==t3k::Variants){
                architecture.setSelectedId(r.architecture,dontSendNotification);
                variants=std::move(r.models);
                filterModels(true);
            }else if(r.action==t3k::Download&&detail()){
                auto& pack=packs[size_t(selected)];
                auto& capture=variants[size_t(models.getSelectedId()-1)];
                RigFile file{r.modelName+"  /  @"+pack.creator+"  /  A"+String(arch()),std::move(r.file),true,
                             {pack.id,arch(),capture.key,pack.title,r.modelName,pack.creator,pack.gear,pack.license,pack.cover}};
                if(destination){
                    notice=destination.apply(file);
                    if(notice.isEmpty()){
                        if(onPreview)onPreview(file);
                        close.onClick();
                        return;
                    }
                }else{
                    auto s=proc.rig.setup();
                    s.nam=true;s.files[2]=std::move(file);
                    if(!proc.configureRig(s))notice=proc.rig.status().error;
                    else if(onPreview)onPreview(s.files[2]);
                }
                updateTone();
            }
        }else if(r.action==t3k::Variants&&r.noModels){
            empty=true;bothEmpty=automatic;
            if(automatic&&detail()&&packs[size_t(selected)].custom>0)
                notice=uiText("This pack uses a custom architecture. Choose an A1 or A2 pack.",
                              "В этом наборе своя архитектура. Выбери набор A1 или A2.");
            else if(automatic)notice=uiText("No A1 or A2 models in this pack. Choose another pack.",
                                             "В наборе нет моделей A1 и A2. Выбери другой набор.");
            else notice=uiText("This pack has no models for A","В наборе нет моделей для A")+String(arch())+".";
        }
        resized();repaint();
    }
    void timerCallback()override{
        if(isShowing()&&connected)updateTone();
        if(busy&&ready.load(std::memory_order_acquire)&&!isThreadRunning()){
            // finish() can immediately start the next request (pinned packs).
            auto completed=std::move(result);const auto automatic=job.tryAlternate;
            job={};result={};ready=false;
            finish(std::move(completed),automatic);
        }else if(!busy&&pollTime>0&&Time::getMillisecondCounterHiRes()>=pollTime)request(t3k::Poll);
    }
    void cancelLogin(){
        cancellingLogin=true;connected=false;code.clear();user.clear();avatar={};
        request(t3k::Logout);
    }
    void hide(){
        destination={};key.clear();
        setVisible(false);
        if(busy)cancelPending=true;
        if(!connected&&!busy&&code.isNotEmpty())cancelLogin();
    }
public:
    std::function<void()> onSignOut,onReturnToAmp,onBack,onReturnToChain;
    std::function<void(const RigFile&)> onPreview;
    explicit ToneView(Processor& p,t3k::Client api=t3k::Client{}):Thread("RIFT catalog"),proc(p),client(std::move(api)){
        setComponentID("toneView");setWantsKeyboardFocus(true);
        for(auto* b:{&close,&login,&activate,&site,&logout,&search,&back,&prev,&next,&load,&settings,&pin,&recall,&recover,&play}){
            b->setComponentID(b->getButtonText());addAndMakeVisible(b);
        }
        close.onClick=[this]{
            const bool chain=bool(destination);
            hide();
            if(chain){if(onReturnToChain)onReturnToChain();}
            else if(direct){if(onReturnToAmp)onReturnToAmp();}
            else if(onBack)onBack();
        };
        play.onClick=[this]{if(destination)close.onClick();else{hide();if(onReturnToAmp)onReturnToAmp();}};
        site.onClick=[] {URL("https://www.tone3000.com/").launchInDefaultBrowser();};
        settings.onClick=[] {URL("https://www.tone3000.com/settings").launchInDefaultBrowser();};
        login.onClick=[this]{if(!busy)request(t3k::Login);};
        activate.onClick=[] {URL("https://www.tone3000.com/activate").launchInDefaultBrowser();};
        logout.onClick=[this]{if(connected)request(t3k::Logout);else cancelLogin();};
        search.onClick=[this]{category.setSelectedId(1,dontSendNotification);refreshList();};
        back.onClick=[this]{
            if(busy)return;
            selected=-1;notice.clear();architecture.setSelectedId(listArchitecture,dontSendNotification);
            if(fromBookmark)request(t3k::List);
            else{resized();repaint();}
        };
        prev.onClick=[this]{--page;request(t3k::List);};
        next.onClick=[this]{++page;request(t3k::List);};
        pin.onClick=[this]{
            if(!detail()||busy)return;
            proc.toneBookmark=proc.toneBookmark.load()==ref()?0:ref();
            proc.dirty();resized();repaint();
        };
        recall.onClick=[this]{if(proc.toneBookmark.load())request(t3k::Pinned);};
        load.onClick=[this]{if(detail()&&models.getSelectedId()&&!loaded())request(t3k::Download);};
        recover.onClick=[this]{
            if(busy||!detail())return;
            if(!variants.empty()){filter.setText({},false);filterModels(true);return;}
            if(empty&&bothEmpty){back.onClick();return;}
            if(empty)architecture.setSelectedId(3-arch(),dontSendNotification);
            requested=arch();request(t3k::Variants);
        };
        addAndMakeVisible(description);description.setComponentID("packDescription");
        description.setMultiLine(true,true);description.setReadOnly(true);description.setCaretVisible(false);
        description.setScrollbarsShown(true);description.setIndents(10,6);
        description.setFont(FontOptions(15.f));
        description.setColour(TextEditor::backgroundColourId,Colour(0xff242321));
        description.setColour(TextEditor::outlineColourId,Colour(0xff403c38));
        description.setColour(TextEditor::textColourId,Colour(0xffdfd7cf));
        for(auto* field:{&key,&query,&filter}){
            addAndMakeVisible(field);field->setJustification(Justification::centredLeft);field->setInputRestrictions(field==&key?256:120);
            field->setColour(TextEditor::backgroundColourId,Colour(0xff121211));
            field->setColour(TextEditor::textColourId,Colour(0xffeeeeee));
            field->setColour(TextEditor::outlineColourId,Colour(0xff635a51));
        }
        filter.setComponentID("modelFilter");filter.setTextToShowWhenEmpty("Find a model in this pack",Colours::lightgrey);
        filter.onTextChange=[this]{if(!busy&&detail())filterModels();};
        key.setComponentID("clientId");key.setPasswordCharacter('*');
        key.setTextToShowWhenEmpty("Publishable Key / client_id",Colours::lightgrey);
        key.onReturnKey=login.onClick;
        query.setTextToShowWhenEmpty("Search amps, makers or pedals",Colours::lightgrey);
        query.onReturnKey=search.onClick;
        for(auto* c:{&category,&architecture,&models}){
            addAndMakeVisible(c);c->setColour(ComboBox::backgroundColourId,Colour(0xff131311));
            c->setColour(ComboBox::textColourId,Colour(0xfff4e9dc));c->setColour(ComboBox::arrowColourId,accent);
        }
        category.addItemList({"Search","Favorites","Downloaded","Created","Trending","Latest"},1);
        category.setSelectedId(5,dontSendNotification);
        models.setComponentID("modelChoices");architecture.setComponentID("architecture");
        models.onChange=[this]{if(!busy){notice.clear();resized();repaint();}};
        architecture.addItemList({"A1","A2"},1);architecture.setSelectedId(1,dontSendNotification);
        category.onChange=[this]{if(connected)refreshList();};
        architecture.onChange=[this]{if(connected){if(detail()){requested=arch();request(t3k::Variants);}else refreshList();}};
        for(int i=0;i<4;i++){
            addAndMakeVisible(rows[i]);
            rows[i].setComponentID("pack"+String(i));
            rows[i].onClick=[this,i]{
                if(!isPositiveAndBelow(i,int(packs.size())))return;
                if(packs[size_t(i)].format!="nam"){notice=uiText("Choose a NAM pack.","Выбери набор в формате NAM.");repaint();return;}
                openPack(i);
            };
        }
        startTimer(100);
    }
    ~ToneView()override{stopTimer();signalThreadShouldExit();waitForThreadToExit(-1);}
    bool signedIn()const{return connected;}
    void dismiss(){if(isVisible())hide();}
    void openFromLibrary(Colour colour){
        open(colour);
        close.setButtonText(uiText("< Library","К библиотеке"));
    }
    void open(Colour colour,bool focusLoaded=false,bool fromAmp=false,ToneDestination target={}){
        destination=std::move(target);revision=-1;
        direct=fromAmp;accent=colour;
        if(!busy&&code.isEmpty())notice.clear();
        updateTone();
        close.setButtonText(destination?uiText("‹  Chain","‹  К цепи"):direct?uiText("< Amp","К усилителю"):uiText("< Models","К моделям"));
        login.setButtonText(uiText("Connect","Подключить"));
        settings.setButtonText(uiText("Get public ID","Получить ID"));
        activate.setButtonText(uiText("Open activation page","Открыть страницу активации"));
        site.setButtonText(uiText("Browse TONE3000","Сайт TONE3000"));
        search.setButtonText(uiText("Search","Найти"));
        prev.setButtonText(uiText("Previous","Назад"));
        next.setButtonText(uiText("Next","Далее"));
        query.setTextToShowWhenEmpty(uiText("Search amps, makers or pedals","Найти усилитель, автора или педаль"),Colours::lightgrey);
        const auto cat=category.getSelectedId();
        category.clear(dontSendNotification);
        category.addItemList({uiText("Search","Поиск"),uiText("Favorites","Избранное"),uiText("Downloaded","Загруженные"),
                              uiText("Created","Мои наборы"),uiText("Trending","Популярное"),uiText("Latest","Новинки")},1);
        category.setSelectedId(cat,dontSendNotification);
        back.setButtonText(uiText("Back","Назад"));
        play.setButtonText(destination?uiText("Back to chain","К цепи"):uiText("Go to Amp","К усилителю"));
        filter.setTextToShowWhenEmpty(uiText("Filter models by name","Поиск по названию модели"),Colours::lightgrey);
        architecture.setTooltip(uiText("NAM architecture. A pack may offer just one version.",
                                       "Архитектура NAM. В наборе может быть только одна версия."));
        pin.setTooltip(uiText("Save the pack and its A1/A2 version in this project. The sound is temporary.",
                              "Запоминает набор и версию A1/A2 в проекте. Звук действует до закрытия проекта."));
        for(auto* b:{&close,&login,&activate,&site,&logout,&search,&back,&prev,&next,&load,&settings,&pin,&recall,&recover,&play}){
            bool hot=b==&login||b==&activate||b==&load||b==&search;
            b->setColour(TextButton::buttonColourId,hot?accent:Colour(0xff322f2c));
            b->setColour(TextButton::textColourOffId,hot?Colours::black:Colours::white);
        }
        play.setColour(TextButton::buttonColourId,Colour(0xff82e2b0));
        play.setColour(TextButton::textColourOffId,Colours::black);
        setVisible(true);toFront(false);resized();repaint();
        if(direct&&!focusLoaded&&connected&&!busy&&detail())back.onClick();
        if(focusLoaded&&connected&&!busy&&current.pack){
            if(detail()&&ref()==current.reference()&&!variants.empty()){
                filter.setText({},false);filterModels(true);
            }else{
                if(detail()){
                    selected=-1;architecture.setSelectedId(listArchitecture,dontSendNotification);
                }
                request(t3k::Pinned,false,current.reference());
            }
        }
        if(isShowing())grabKeyboardFocus();
    }
    bool keyPressed(const KeyPress& k)override{if(k!=KeyPress::escapeKey)return false;close.onClick();return true;}
    void resized()override{
        auto b=card();
        auto put=[&](Component& c,bool visible,int x,int y,int w,int h=35,bool enabled=true){
            c.setVisible(visible);c.setEnabled(enabled&&(!busy||&c==&close||&c==&site));
            c.setBounds(b.getX()+x,b.getY()+y,w,h);
        };
        bool start=!connected&&code.isEmpty(),pending=!connected&&!start,list=connected&&!detail();
        put(close,true,560,16,117);put(site,true,428,16,124);
        put(key,start,58,296,392,40);put(login,start,460,296,181,40);
        put(settings,start,58,179,164,42);put(activate,pending,223,314,254,42);
        logout.setButtonText(pending?uiText("Cancel","Отмена"):uiText("Sign out","Выйти"));put(logout,connected||pending,328,16,92);
        logout.setTooltip(pending?uiText("Cancel sign-in and keep the current sound.","Отменить подключение и сохранить текущий звук."):
                                  uiText("Sign out and unload online previews.","Выйти и выгрузить онлайн-модели."));
        // Only the search endpoint accepts an architecture filter.
        const bool searching=category.getSelectedId()==1;
        put(category,list,24,76,156);put(query,list,189,76,searching?314:388);
        put(search,list,searching?511:585,76,91);
        if(detail())put(architecture,true,24,337,76);
        else put(architecture,list&&searching,610,76,67);
        for(int i=0;i<4;i++){
            bool on=list&&i<int(packs.size());
            if(on){rows[i].pack=packs[size_t(i)];rows[i].setTitle(rows[i].pack.title);}
            put(rows[i],on,24,125+68*i,652,62);
        }
        put(prev,list,24,406,108,33,page>1);put(next,list,570,406,106,33,page<pages);
        put(back,detail(),24,76,90);
        const auto bookmark=proc.toneBookmark.load();
        const bool pinned=detail()&&bookmark==ref();
        pin.setButtonText((pinned?uiText("Unpin A","Открепить A"):uiText("Pin A","Закрепить A"))+String(arch()));
        put(pin,detail(),530,76,146,35,pinned||!variants.empty());
        recall.setButtonText(uiText("Pinned pack","Закладка")+String("  A")+String(int(bookmark&3)));
        put(recall,list&&bookmark>0,143,405,138);
        put(description,detail(),24,223,652,101);
        put(filter,detail(),111,337,350,35,!variants.empty());
        const bool chosen=models.getSelectedId()!=0;
        const bool active=loaded();
        models.setTextWhenNothingSelected(busy?uiText("Checking models...","Проверяем модели..."):
            !variants.empty()?uiText("Nothing matches this filter","Нет совпадений"):
            empty?uiText("No models available","Нет доступных моделей"):uiText("Could not fetch models","Не удалось получить список"));
        put(models,detail(),24,383,468,40,chosen);
        load.setButtonText(busy&&chosen?uiText("Loading...","Загружаем..."):
             !destination?uiText("Load model","Загрузить"):destination.replace?uiText("Replace block","Заменить блок"):
             uiText("Add to chain","Добавить в цепь"));
        put(load,detail()&&!active&&(chosen||busy),504,383,172,40,chosen&&!active);
        put(play,detail()&&active,504,383,172,40);
        recover.setButtonText(!variants.empty()?uiText("Clear filter","Сбросить фильтр"):
             empty?(bothEmpty?uiText("Other packs","Другие наборы"):uiText("Show A","Открыть A")+String(3-arch())):
             uiText("Retry","Повторить"));
        put(recover,detail()&&!busy&&!chosen,504,383,172,40);
    }
    void paint(Graphics& g)override{
        const auto b=card();
        auto title=[&](String text,int x,int y,int w,int h,float font,bool hot=false,int lines=1){
            Graphics::ScopedSaveState save(g);
            if(!g.reduceClipRegion(Rectangle<int>(b.getX()+x,b.getY()+y,w,h)))return;
            g.setColour(hot?accent:Colour(0xfff0e9df));
            g.setFont(FontOptions(font,hot?Font::bold:Font::plain));
            g.drawFittedText(text,b.getX()+x,b.getY()+y,w,h,Justification::centredLeft,lines,.8f);
        };
        auto picture=[&](const Image& img,int x,int y,int w,int h){
            if(img.isValid())g.drawImageWithin(img,b.getX()+x,b.getY()+y,w,h,RectanglePlacement::centred);
        };
        g.fillAll(Colour(0xd9111010));g.setColour(Colour(0xff1a1918));g.fillRoundedRectangle(b.toFloat(),14);
        g.setColour(Colour(0xff64584d));g.drawRoundedRectangle(b.toFloat(),14,1);
        picture(logo,24,17,159,30);
        g.setColour(Colour(0xff48423d));g.fillRect(b.getX(),b.getY()+63,b.getWidth(),1);
        if(!connected&&code.isEmpty()){
            title(destination?destination.label:uiText("RIFT   /   ONLINE MODELS","RIFT   /   ОНЛАЙН-МОДЕЛИ"),58,82,583,25,16,true);
            title(uiText("Connect to TONE3000","Подключиться к TONE3000"),58,111,585,46,34);
            title(uiText("Copy the Publishable Key (client_id) from your TONE3000 settings. Keep the Secret Key private.",
                         "В настройках TONE3000 скопируй Publishable Key (client_id). Secret Key оставь при себе."),236,164,405,72,17,false,3);
            title(uiText("Paste the public ID below, then choose Connect.","Вставь публичный ID и нажми «Подключить»."),58,249,583,34,18);
            title(uiText("Confirm the code in your browser. The catalog will open here.",
                         "Подтверди код в браузере. Каталог откроется здесь."),58,349,583,49,17,false,2);
            title(uiText("Access lasts until you close the editor. Your project stores no sign-in details.",
                         "Вход действует до закрытия редактора. Данные входа в проект не записываются."),58,400,583,47,15,false,2);
        }else if(!connected){
            title(uiText("CONNECT THIS SESSION","ПОДКЛЮЧЕНИЕ"),84,101,510,37,18,true);
            title(uiText("Open www.tone3000.com/activate and confirm this code.","Подтверди код на www.tone3000.com/activate"),84,151,534,42,19);
            title(code,179,198,420,96,59,true);
            title(uiText("Keep this window open until the connection finishes.","Не закрывай окно до завершения подключения."),117,376,507,34,17);
        }else{
            artwork(g,{b.getX()+195,b.getY()+22,25,25},avatar,user,true);title("@"+user,224,18,98,33,14);
            if(!detail()){
                title(uiText("Page ","Страница ")+String(page)+" / "+String(pages),294,407,119,31,16);
                if(current.pack&&!busy&&notice.isEmpty())
                    title(uiText("Loaded","Загружена")+"   /   A"+String(current.architecture)+"   /   "+current.model,24,459,652,42,16,true,2);
            }else{
                auto& p=packs[size_t(selected)];
                const auto bookmark=proc.toneBookmark.load();
                const bool pinned=bookmark==ref();
                title(destination?destination.label:pinned?uiText("Pinned to this project. Sound is temporary.","Набор закреплён. Звук только на время сессии."):
                      bookmark?uiText("Pinning replaces your project bookmark.","Новый набор заменит закладку в проекте."):
                               uiText("Pin a pack to find it again in this project.","Закрепи набор, чтобы вернуться к нему в проекте."),128,76,396,35,15);
                artwork(g,{b.getX()+24,b.getY()+121,92,92},p.cover,p.title,false);
                title(p.title,132,118,544,47,22,true,2);
                artwork(g,{b.getX()+132,b.getY()+167,21,21},p.portrait,p.creator,true);
                title("@"+p.creator,161,164,510,26,16);
                auto gear=p.gear=="amp-cab"?uiText("Amp + Cab","Усилитель + кабинет"):p.gear;
                title(gear+"    /    "+p.format.toUpperCase()+(p.license.isEmpty()?String():"    /    "+p.license),132,190,542,24,15);
                if(!variants.empty()){
                    auto amount=uiText("Models","Моделей")+"   "+String(models.getNumItems())+" / "+String(int(variants.size()));
                    if(arch()!=requested)amount=uiText("Only A","Только A")+String(arch())+"   /   "+amount;
                    title(amount,474,337,202,35,15,true);
                }
                if(notice.isNotEmpty()){title(notice,24,439,650,64,16,true,3);return;}
                auto line=[&](String text,Colour color){
                    g.setColour(color);g.setFont(FontOptions(17.f,Font::bold));
                    g.drawFittedText(text,b.getX()+25,b.getY()+433,650,26,Justification::centredLeft,1,.85f);
                };
                if(loaded()){
                    const bool on=!destination&&bypass.isEmpty();
                    line((on?uiText("Active","Активна"):uiText("Loaded","Загружена"))+String("    /    A")+String(arch())+"    /    "+
                         (destination?destination.label:on?uiText("Ready to play","Можно играть"):bypass),on?Colour(0xff82e2b0):accent);
                    title(toneCabHint(current.includesCab(),!destination&&cabinetOn),24,459,652,24,15,!destination&&current.includesCab()&&cabinetOn);
                    title(uiText("Session only. Load the model again after reopening your project.",
                                 "После открытия проекта модель нужно загрузить заново."),24,483,652,24,15);
                }else if(!models.getSelectedId()){
                    title(uiText("Try a shorter name or clear the filter.","Попробуй другое название или сбрось фильтр."),24,453,652,32,16,true);
                }else{
                    line(uiText("Lower the monitor volume before loading.","Убавь громкость перед загрузкой."),accent);
                    title(current.pack?uiText("Current model   /   ","Сейчас загружена   /   ")+current.model:
                          destination?uiText("Session only. Load this model again when you reopen the project.",
                                             "Только на время сессии. При открытии проекта загрузи модель заново.") :
                          uiText("Loading replaces the amp model in this session.","Загрузка заменит модель усилителя в этой сессии."),24,459,652,24,15);
                    const bool withCab=p.gear=="amp-cab"||p.gear=="full-rig";
                    if(withCab||!destination)title(withCab?toneCabHint(true,!destination&&cabinetOn):
                        uiText("Reload the model when you reopen the project.","При открытии проекта загрузи модель заново."),
                        24,483,652,24,15);
                }
                return;
            }
        }
        if(destination&&connected&&!detail()&&!busy&&!current.pack&&packs.size()&&notice.isEmpty())
            title(destination.label,24,457,652,50,16,true,2);
        else title(notice,24,457,652,50,16,true,2);
    }
};
}
