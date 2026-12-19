#pragma once
#include "ToneClient.h"
extern "C" const unsigned char riftToneBegin[],riftToneEnd[],riftMarkBegin[],riftMarkEnd[];
namespace rift {
inline Image toneLogo(bool small=false){
    auto* a=small?riftMarkBegin:riftToneBegin;
    auto* b=small?riftMarkEnd:riftToneEnd;
    return ImageFileFormat::loadFrom(a,size_t(b-a));
}
class ToneView final : public Component,private Timer,private Thread {
    Processor& proc;
    t3k::Client client;
    t3k::Job job;
    t3k::Result result;
    std::atomic<bool> ready{false};
    bool busy=false,connected=false,cancelPending=false;
    double pollTime=0;
    int page=1,pages=1,selected=-1;
    Image logo=toneLogo(),avatar;
    String code,notice,user;
    Colour accent{0xffffa448};
    std::vector<t3k::Pack> packs;
    TextEditor key,query,filter;
    StringArray variants;
    void filterModels(){
        const auto text=filter.getText().trim();
        models.clear(dontSendNotification);
        for(int i=0;i<variants.size();++i)if(variants[i].containsIgnoreCase(text))
            models.addItem(variants[i],i+1);
        if(models.getNumItems())models.setSelectedItemIndex(0,dontSendNotification);
        else models.setTextWhenNothingSelected("No matching models");
        resized();repaint();
    }
    TextButton close{"Done"},login{"Connect"},activate{"Open activation page"},site{"Browse TONE3000"},
               logout{"Sign out"},search{"Search"},back{"Back"},prev{"Previous"},next{"Next"},load{"Load model"},settings{"Get client ID"};
    TextButton pin{"Pin pack"},recall{"Pinned pack"};
    ComboBox category,architecture,models;
    static void artwork(Graphics& g,Rectangle<int> r,const Image& img,String label,bool portrait){
        g.setColour(portrait?Colour(0xff51473f):Colour(0xff161412));
        g.fillRoundedRectangle(r.toFloat(),5.f);
        if(img.isValid()){g.drawImageWithin(img,r.getX(),r.getY(),r.getWidth(),r.getHeight(),RectanglePlacement::centred);return;}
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
            g.drawText(pack.license,411,32,227,23,Justification::centredRight);
        }
    };
    Row rows[4];
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(700,528);}
    bool detail()const{return isPositiveAndBelow(selected,int(packs.size()));}
    void run()override{
        result=client.perform(job);
        ready.store(true,std::memory_order_release);
    }
    void request(t3k::Action type){
        if(busy)return;
        job={type,type==t3k::Login?key.getText():query.getText().trim(),category.getSelectedItemIndex(),
             page,detail()?packs[size_t(selected)].id:0,architecture.getSelectedId(),models.getSelectedId()-1};
        if(type==t3k::Pinned){
            const auto ref=proc.toneBookmark.load();
            job.toneId=int(ref>>2);job.architecture=int(ref&3);
            architecture.setSelectedId(job.architecture,dontSendNotification);
        }
        if(type==t3k::Login)key.clear();
        if(type==t3k::List){selected=-1;packs.clear();}
        if(type==t3k::Variants){variants.clear();filter.setText({},false);models.clear(dontSendNotification);}
        notice=type==t3k::Poll?"Waiting for confirmation...":type==t3k::Download?"Preparing model...":"Connecting to TONE3000...";
        ready=false;busy=true;pollTime=0;
        if(!startThread()){job={};busy=false;notice="Could not start the network worker.";}
        resized();repaint();
    }
    void refreshList(){page=1;request(t3k::List);}
    void clearPreview(){
        auto s=proc.rig.setup();
        if(s.files[2].online){
            s.files[2]={};s.nam=false;proc.configureRig(s);
        }
    }
    void finish(t3k::Result r){
        busy=false;connected=r.connected;code=r.code;user=r.user;avatar=r.avatar;
        notice=r.error;
        if(cancelPending){
            cancelPending=false;
            if(r.action==t3k::Login||r.action==t3k::Poll){request(t3k::Logout);return;}
            if(r.action==t3k::Download){notice="Preview cancelled.";return;}
        }
        if(!connected){
            variants.clear();if(onSignOut)onSignOut();
            packs.clear();selected=-1;models.clear(dontSendNotification);
            for(auto& row:rows)row.pack={};
            if(code.isNotEmpty()){
                pollTime=Time::getMillisecondCounterHiRes()+1000.*r.seconds;
                notice="Waiting for confirmation in the browser...";
            }
            if(r.action==t3k::Logout){
                clearPreview();query.clear();key.clear();category.setSelectedId(1,dontSendNotification);
                notice="Signed out. Online preview cleared.";
            }
        }else if(r.error.isEmpty()){
            if(r.action==t3k::Pinned&&r.packs.size()==1){
                packs=std::move(r.packs);selected=0;page=pages=1;
                request(t3k::Variants);return;
            }
            if(r.action==t3k::Poll||r.action==t3k::List){
                packs=std::move(r.packs);selected=-1;pages=r.pages;
                if(packs.empty())notice="No results. Try a different query, category or NAM architecture.";
                else notice="Select a tone to view its models. Downloads start only when you choose Load model.";
            }else if(r.action==t3k::Variants){
                for(auto& model:r.models)variants.add(model.name+"   /   "+model.size);
                filterModels();
                notice="Lower the monitor volume before loading. Models vary in level.";
            }else if(r.action==t3k::Download&&detail()){
                auto& pack=packs[size_t(selected)];
                auto s=proc.rig.setup();
                s.nam=true;s.files[2]={r.modelName+"  /  @"+pack.creator+"  /  "+pack.license,std::move(r.file),true};
                if(proc.configureRig(s)){
                    notice=proc.enabledBlock(Route::Amplifier)?"Active for this session. Open the pack again after reloading the project.":"Model loaded. Enable the Amp block to hear it.";
                }else notice=proc.rig.status().error;
            }
        }
        resized();repaint();
    }
    void timerCallback()override{
        if(busy&&ready.load(std::memory_order_acquire)&&!isThreadRunning()){
            job={};finish(std::move(result));result={};ready=false;
        }else if(!busy&&pollTime>0&&Time::getMillisecondCounterHiRes()>=pollTime)request(t3k::Poll);
    }
    void hide(){
        setVisible(false);
        if(busy)cancelPending=true;
        if(!connected&&!busy&&code.isNotEmpty())request(t3k::Logout);
    }
public:
    std::function<void()> onSignOut;
    explicit ToneView(Processor& p,t3k::Client api=t3k::Client{}):Thread("RIFT catalog"),proc(p),client(std::move(api)){
        setComponentID("toneView");setWantsKeyboardFocus(true);
        for(auto* b:{&close,&login,&activate,&site,&logout,&search,&back,&prev,&next,&load,&settings,&pin,&recall}){
            b->setComponentID(b->getButtonText());addAndMakeVisible(b);
        }
        close.onClick=[this]{hide();};
        site.onClick=[] {URL("https://www.tone3000.com/").launchInDefaultBrowser();};
        settings.onClick=[] {URL("https://www.tone3000.com/settings").launchInDefaultBrowser();};
        login.onClick=[this]{if(!busy)request(t3k::Login);};
        activate.onClick=[] {URL("https://www.tone3000.com/activate").launchInDefaultBrowser();};
        logout.onClick=[this]{request(t3k::Logout);};
        search.onClick=[this]{category.setSelectedId(1,dontSendNotification);refreshList();};
        back.onClick=[this]{selected=-1;notice.clear();refreshList();};
        prev.onClick=[this]{--page;request(t3k::List);};
        next.onClick=[this]{++page;request(t3k::List);};
        pin.onClick=[this]{
            if(!detail()||busy)return;
            auto ref=(int64(packs[size_t(selected)].id)<<2)|architecture.getSelectedId();
            proc.toneBookmark=proc.toneBookmark.load()==ref?0:ref;
            proc.dirty();
            notice=proc.toneBookmark.load()?"Pack ID pinned to this project. Reconnect and choose Pinned pack to browse it again.":"Project bookmark removed.";
            resized();repaint();
        };
        recall.onClick=[this]{request(t3k::Pinned);};
        load.onClick=[this]{request(t3k::Download);};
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
        architecture.addItemList({"A1","A2"},1);architecture.setSelectedId(1,dontSendNotification);
        category.onChange=[this]{if(connected)refreshList();};
        architecture.onChange=[this]{if(connected){if(detail())request(t3k::Variants);else refreshList();}};
        for(int i=0;i<4;i++){
            addAndMakeVisible(rows[i]);
            rows[i].setComponentID("pack"+String(i));
            rows[i].onClick=[this,i]{
                if(!isPositiveAndBelow(i,int(packs.size())))return;
                if(packs[size_t(i)].format!="nam"){notice="This browser supports NAM packs. Choose a NAM tone.";repaint();return;}
                selected=i;request(t3k::Variants);
            };
        }
        startTimer(100);
    }
    ~ToneView()override{stopTimer();signalThreadShouldExit();waitForThreadToExit(-1);}
    void open(Colour colour){
        accent=colour;
        for(auto* b:{&close,&login,&activate,&site,&logout,&search,&back,&prev,&next,&load,&settings,&pin,&recall}){
            bool hot=b==&login||b==&activate||b==&load||b==&search;
            b->setColour(TextButton::buttonColourId,hot?accent:Colour(0xff322f2c));
            b->setColour(TextButton::textColourOffId,hot?Colours::black:Colours::white);
        }
        setVisible(true);toFront(false);resized();repaint();
        if(isShowing())grabKeyboardFocus();
    }
    bool keyPressed(const KeyPress& k)override{if(k!=KeyPress::escapeKey)return false;hide();return true;}
    void resized()override{
        auto b=card();
        auto put=[&](Component& c,bool visible,int x,int y,int w,int h=35,bool enabled=true){
            c.setVisible(visible);c.setEnabled(enabled&&(!busy||&c==&close||&c==&site));
            c.setBounds(b.getX()+x,b.getY()+y,w,h);
        };
        bool start=!connected&&code.isEmpty(),pending=!connected&&!start,list=connected&&!detail();
        put(close,true,598,16,79);put(site,true,428,16,160);
        put(key,start,58,277,385,40);put(login,start,452,277,181,40);
        put(settings,start,58,338,158);put(activate,pending,223,314,254,42);
        logout.setButtonText(pending?"Cancel":"Sign out");put(logout,connected||pending,328,16,92);
        put(category,list,24,76,156);put(query,list,189,76,314);put(search,list,511,76,91);
        put(architecture,connected,610,76,67);
        for(int i=0;i<4;i++){
            bool on=list&&i<int(packs.size());
            if(on){rows[i].pack=packs[size_t(i)];rows[i].setTitle(rows[i].pack.title);}
            put(rows[i],on,24,125+68*i,652,62);
        }
        put(prev,list,24,406,108,33,page>1);put(next,list,570,406,106,33,page<pages);
        put(back,detail(),24,76,94);put(filter,detail(),128,76,312);
        const auto ref=proc.toneBookmark.load();
        pin.setButtonText(detail()&&(ref>>2)==packs[size_t(selected)].id&&(ref&3)==architecture.getSelectedId()?"Unpin pack":"Pin pack");
        put(pin,detail(),452,76,145);
        put(recall,list&&ref>0,143,405,126);
        put(models,detail(),24,340,468,40);put(load,detail(),504,340,172,40,models.getSelectedId()!=0);
    }
    void paint(Graphics& g)override{
        const auto b=card();
        auto title=[&](String text,int x,int y,int w,int h,float font,bool hot=false,int lines=1){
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
            title("RIFT   /   ONLINE CAPTURES",58,103,570,25,16,true);
            title("Find your next amp",58,134,585,46,34);
            title("Browse NAM captures from the TONE3000 community and load a model into your amp block. Authorize this session with a code on your phone or computer.",58,187,565,72,18,false,3);
            title("Use the publishable key only. Never enter a secret.",230,335,410,40,16);
            title("The code and account token stay out of projects. Reconnect after closing the editor.",58,393,578,53,16,false,2);
        }else if(!connected){
            title("CONNECT THIS SESSION",84,101,510,37,18,true);
            title("Open www.tone3000.com/activate and confirm this code.",84,151,534,42,19);
            title(code,179,198,420,96,59,true);
            title("Keep this window open until the connection finishes.",117,376,507,34,17);
        }else{
            artwork(g,{b.getX()+195,b.getY()+22,25,25},avatar,user,true);title("@"+user,224,18,98,33,14);
            if(!detail()){
                title("Page "+String(page)+" / "+String(pages),283,407,197,31,16);
            }else{
                auto& p=packs[size_t(selected)];
                title("MODEL DETAILS",135,76,303,34,16,true);
                artwork(g,{b.getX()+24,b.getY()+132,126,126},p.cover,p.title,false);
                title(p.title,166,123,509,44,22,true,2);
                artwork(g,{b.getX()+166,b.getY()+173,25,25},p.portrait,p.creator,true);title("@"+p.creator,199,168,470,35,17);
                title(p.gear+"   /   "+p.format.toUpperCase()+"   /   "+p.license,166,204,506,31,16);
                title(p.details,166,238,505,85,15,false,4);
                title("Pin pack saves its ID only. Sign in again to reopen the pack.\nThe online sound remains temporary. Use a licensed local file to embed it.",24,392,652,51,16,false,2);
            }
        }
        title(notice,24,457,652,50,16,true,2);
    }
};
}
