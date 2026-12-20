#pragma once
#include "UiLanguage.h"
namespace rift {
// Shared geometry and controls keep both Live pages aligned at every scale.
struct LiveStyle {
    using Box=Rectangle<float>;
    struct Ink {
        Colour accent,fg,muted,edge,base,panel,black;
    } c;
    static void text(Graphics& g,Box b,const String& s,float px,Colour col,bool heavy=true,
                     int align=Justification::centredLeft,float tracking=.01f){
        g.setColour(col);g.setFont(FontOptions(px,heavy?Font::bold:Font::plain).withKerningFactor(tracking));
        g.drawFittedText(s,b.toNearestInt(),Justification(align),1,.65f);
    }
    static void tile(Graphics& g,Box b,Colour bg,Colour edge,float radius=11){
        g.setColour(bg);g.fillRoundedRectangle(b,radius);
        g.setColour(edge);g.drawRoundedRectangle(b.reduced(.65f),radius,1.3f);
    }
    struct Pad final:TextButton {
        Ink ink;
        int scene=-1;
        bool primary=false,highlight=false;
        explicit Pad(String name={}):TextButton(name){
            setComponentID("stage"+name.removeCharacters(" "));setTitle(name);
            setMouseCursor(MouseCursor::PointingHandCursor);
        }
        void paintButton(Graphics& g,bool over,bool down)override{
            const bool enabled=isEnabled(),on=enabled&&(primary||getToggleState());
            auto b=getLocalBounds().toFloat();
            auto fg=on?ink.black:enabled?(highlight?ink.accent:ink.fg):ink.muted.withAlpha(.55f);
            auto bg=on?ink.accent:ink.panel;
            if(enabled&&(over||down))bg=bg.interpolatedWith(ink.fg,down?.22f:.1f);
            tile(g,b,bg,on||over||hasKeyboardFocus(false)?ink.accent:ink.edge,7);
            if(scene>=0){
                const float h=b.getHeight();
                LiveStyle::text(g,{0,h*.05f,b.getWidth(),h*.63f},String(scene+1),h*.6f,fg,true,Justification::centred);
                LiveStyle::text(g,{7,h*.64f,b.getWidth()-14,h*.26f},enabled?getButtonText():uiText("EMPTY","ПУСТО"),
                     h*.157f,fg,true,Justification::centred);
            }else{
                const float size=jmin(b.getWidth()*.16f,b.getHeight()*.4f);
                LiveStyle::text(g,b.reduced(6,3),getButtonText(),size,fg,true,Justification::centred);
            }
        }
    };
    void applyLiveStyle(Component& parent,const Theme& t){
        c={t.accent,t.text,t.tint(0xffbeb8b3),t.tint(0xff46433e),t.tint(0xff141313),t.tint(0xff232220),t.tint(0xff0d0c0c)};
        for(auto* child:parent.getChildren())if(auto* pad=dynamic_cast<Pad*>(child))pad->ink=c;
    }
    void liveHeader(Graphics& g){
        for(int i=0;i<3;i++){
            Path stripe;stripe.addRectangle(43.f+i*12,29.f,8.f,27.f);
            g.setColour(c.accent);g.fillPath(stripe,AffineTransform::shear(-.34f,0));
        }
        text(g,{85,17,111,48},"LIVE",34,c.fg);
        g.setColour(c.edge);g.drawLine(23,84,935,84);
    }
};
class SceneView final:public Component,private LiveStyle,private Timer {
    Processor& proc;
    Pad take[4],save[4],clear[4],close,bank,stage,persist;
    TextEditor title;
    String notice;
    int confirm=-1;
    var candidate;
    float scale()const{return jmax(.01f,jmin(getWidth()/960.f,getHeight()/730.f));}
    Point<float> origin()const{return {(getWidth()-960*scale())*.5f,(getHeight()-730*scale())*.5f};}
    void reset(){confirm=-1;candidate=var{};notice.clear();}
    bool confirmed(int action,int slot){
        auto old=proc.scenes.read(slot);
        if(!old.isObject()||(confirm==action&&candidate.getDynamicObject()==old.getDynamicObject())){
            reset();return true;
        }
        candidate=old;confirm=action;
        notice=(action<4?uiText("Replace scene ","Заменить сцену "):uiText("Clear scene ","Очистить сцену "))+String(slot+1)
              +uiText("? Confirm in that row or press Esc.","? Подтверди в строке или нажми Esc.");
        return false;
    }
    void timerCallback()override{
        if(!isVisible())return;
        if(confirm>=0&&candidate.getDynamicObject()!=proc.scenes.read(confirm%4).getDynamicObject())reset();
        for(int i=0;i<4;i++){
            const auto v=proc.scenes.read(i);
            take[i].setEnabled(v.isObject());clear[i].setEnabled(v.isObject());
            take[i].setButtonText(v.isObject()?v["name"].toString():uiText("Empty","Пусто"));
            take[i].setToggleState(i==proc.activeScene(),dontSendNotification);
            clear[i].setButtonText(confirm==i+4?uiText("Confirm","Подтвердить"):uiText("Clear","Очистить"));
            save[i].setButtonText(confirm==i?uiText("Confirm","Подтвердить"):v.isObject()?uiText("Replace","Заменить"):uiText("Store","Записать"));
            clear[i].setToggleState(confirm==i+4,dontSendNotification);
            save[i].setToggleState(confirm==i,dontSendNotification);
        }
        repaint();
    }
    void install(TextButton& b,String id,std::function<void()> f){
        addAndMakeVisible(b);b.setComponentID(id);
        b.setMouseCursor(MouseCursor::PointingHandCursor);
        b.onClick=[this,f=std::move(f)]{f();timerCallback();};
    }
public:
    std::function<void()> showStage,savePreset;
    explicit SceneView(Processor& p):proc(p){
        setComponentID("sceneBank");setWantsKeyboardFocus(true);setOpaque(true);
        for(int i=0;i<4;++i){
            install(take[i],"scene"+String(i),[this,i]{
                reset();
                if(proc.recallScene(i))notice=uiText("Playing scene ","Играет сцена ")+String(i+1);
                else notice=uiText("This scene could not be recalled.","Не удалось загрузить сцену.");
            });
            install(save[i],"store"+String(i),[this,i]{
                if(!confirmed(i,i))return;
                if(proc.saveScene(i,title.getText())){
                    title.setText({},false);notice=uiText("Stored scene ","Сцена ")+String(i+1)+uiText(". Save the preset to keep this bank."," записана. Сохрани пресет со сценами.");
                }else notice=uiText("Choose a valid scene name.","Проверь название сцены.");
            });
            install(clear[i],"clear"+String(i),[this,i]{
                if(confirmed(4+i,i)){proc.clearScene(i);notice=uiText("Scene cleared.","Сцена очищена.");}
            });
        }
        install(close,"closeScenes",[this]{setVisible(false);});
        install(bank,"liveScenes",[this]{reset();});
        install(stage,"liveStage",[this]{if(showStage){setVisible(false);showStage();}});
        install(persist,"saveScenes",[this]{reset();if(savePreset)savePreset();});
        bank.setToggleState(true,dontSendNotification);
        title.setInputRestrictions(48);title.setComponentID("sceneLabel");
        title.onTextChange=[this]{reset();};
        title.onEscapeKey=[this]{keyPressed(KeyPress(KeyPress::escapeKey));};
        addAndMakeVisible(title);
    }
    void open(){
        title.setTextToShowWhenEmpty(uiText("Optional name for the next scene","Имя новой сцены (необязательно)"),Colours::lightgrey);
        title.setTitle(uiText("Scene name","Название сцены"));
        close.setButtonText(uiText("Done","Готово"));
        bank.setButtonText(uiText("Scenes","Сцены"));
        stage.setButtonText(uiText("Stage","Концерт"));
        persist.setButtonText(uiText("Save preset…","Сохранить пресет…"));
        reset();applyLiveStyle(*this,proc.palette());
        title.setColour(TextEditor::backgroundColourId,c.black);
        title.setColour(TextEditor::outlineColourId,c.edge);
        title.setColour(TextEditor::focusedOutlineColourId,c.accent);
        persist.highlight=true;
        setVisible(true);toFront(false);timerCallback();if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{if(isVisible())startTimerHz(12);else stopTimer();}
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        if(confirm>=0){reset();timerCallback();}else setVisible(false);
        return true;
    }
    void resized()override{
        auto place=[&](Component& child,Rectangle<float> b){child.setBounds((b*scale()).translated(origin().x,origin().y).toNearestInt());};
        place(bank,{203,17,134,49});place(stage,{345,17,134,49});place(close,{824,17,111,49});
        place(title,{491,128,421,50});place(persist,{677,589,258,54});
        title.applyFontToAllText(FontOptions(20*scale()));title.setIndents(roundToInt(12*scale()),roundToInt(11*scale()));
        for(int i=0;i<4;i++){
            float y=267+i*77.f;
            place(take[i],{83,y,468,60});place(save[i],{567,y,176,60});place(clear[i],{759,y,176,60});
        }
    }
    void paint(Graphics& g)override{
        g.fillAll(c.base);g.addTransform(AffineTransform::scale(scale()).translated(origin().x,origin().y));
        const auto accent=c.accent,muted=c.muted;
        auto text=[&](String s,int x,int y,int width,float size,Colour colour,int weight=Font::bold){
            g.setColour(colour);g.setFont(FontOptions(size,weight));g.drawFittedText(s,x,y,width,40,Justification::centredLeft,1,.75f);
        };
        liveHeader(g);
        g.setColour(c.edge);g.drawLine(23,679,935,679);
        tile(g,{23,105,912,97},c.panel,c.edge);
        text(uiText("CURRENT TONE","ТЕКУЩИЙ ЗВУК"),44,107,418,16,accent);
        text(proc.patchName(),44,146,418,26,c.fg);
        text(uiText("RECALL SCENE","ЗАГРУЗИТЬ СЦЕНУ"),83,219,450,16,muted);
        text(uiText("STORE CURRENT TONE","ЗАПИСАТЬ ЗВУК"),567,219,184,16,muted);
        for(int i=0;i<4;i++)text("0"+String(i+1),28,277+i*77,50,24,i==proc.activeScene()?accent:muted);
        text(uiText("Save these scenes before loading a song or user preset.","До загрузки песни или своего пресета сохрани сцены."),27,574,633,19,c.fg);
        text(uiText("NAM and IR files stay in the session.","Файлы NAM и IR остаются в текущей сессии."),27,611,633,18,muted,Font::plain);
        text(notice.isEmpty()?uiText("Click a scene to recall it. Use Stage to play your set.","Нажми сцену для загрузки. Открой «Концерт» для игры по сет-листу."):notice,
             27,685,908,18,notice.isEmpty()?muted:accent);
    }
};
}
