#pragma once
#include "UiLanguage.h"
namespace rift {
class SceneView final:public Component,private Timer {
    Processor& proc;
    TextButton take[4],save[4],clear[4],close{"Done"},compare,match,reset{"Reset levels"};
    TextEditor title;
    Colour accent{0xffffa658};
    String notice;
    int confirm=-1;
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(jmin(824,getWidth()-28),jmin(560,getHeight()-26));}
    void timerCallback()override{
        if(!isVisible())return;
        for(int i=0;i<4;i++){
            const auto v=proc.scenes.read(i);
            take[i].setEnabled(v.isObject());clear[i].setEnabled(v.isObject());
            take[i].setButtonText(v.isObject()?v["name"].toString():uiText("Empty","Пусто"));
            take[i].setToggleState(i==proc.activeScene(),dontSendNotification);
            clear[i].setButtonText(confirm==i?uiText("Confirm","Точно?"):uiText("Clear","Очистить"));
            save[i].setButtonText(v.isObject()?uiText("Replace","Заменить"):uiText("Store","Сохранить"));
        }
        compare.setButtonText(proc.library.sideB?"B  >  A":"A  >  B");
        match.setButtonText(proc.compareLevels.on()?uiText("Match on","Уровни вкл"):uiText("Match off","Уровни выкл"));
        match.setToggleState(proc.compareLevels.on(),dontSendNotification);
        reset.setEnabled(proc.compareLevels.on());
        repaint();
    }
    void install(TextButton& b,String id,std::function<void()> f){
        addAndMakeVisible(b);b.setComponentID(id);
        b.setColour(TextButton::buttonColourId,Colour(0xff333539));
        b.setColour(TextButton::textColourOffId,Colour(0xffe6e5e3));
        b.setColour(TextButton::textColourOnId,Colours::black);
        b.onClick=[this,f=std::move(f)]{f();timerCallback();};
    }
public:
    explicit SceneView(Processor& p):proc(p){
        setComponentID("sceneBank");setWantsKeyboardFocus(true);
        for(int i=0;i<4;++i){
            install(take[i],"scene"+String(i),[this,i]{
                confirm=-1;
                if(proc.recallScene(i)){notice=uiText("Playing scene ","Играет сцена ")+String(i+1);title.setText({},false);}
                else notice=uiText("This scene could not be recalled.","Не удалось загрузить сцену.");
            });
            install(save[i],"store"+String(i),[this,i]{
                confirm=-1;
                if(proc.saveScene(i,title.getText())){
                    title.setText({},false);notice=uiText("Stored scene ","Сцена ")+String(i+1)+uiText(". Use Save new in the preset library to keep this bank."," сохранена. Сохрани банк как новый пресет в библиотеке.");
                }else notice=uiText("Choose a valid scene name.","Проверь название сцены.");
            });
            install(clear[i],"clear"+String(i),[this,i]{
                if(confirm==i){proc.clearScene(i);confirm=-1;notice=uiText("Scene cleared.","Сцена очищена.");}
                else{confirm=i;notice=uiText("Press Confirm to clear scene ","Нажми «Точно?», чтобы очистить сцену ")+String(i+1)+".";}
            });
        }
        install(close,"closeScenes",[this]{setVisible(false);});
        install(compare,"swap",[this]{proc.compare();confirm=-1;notice=uiText("Comparing two sets of guitar controls.","Сравнение двух вариантов гитарного звука.");});
        install(match,"match",[this]{proc.compareLevels.arm(!proc.compareLevels.on());notice=uiText("Play the same part in each slot to measure levels.","Сыграй одну партию в каждом слоте для замера уровня.");});
        install(reset,"resetMatch",[this]{proc.compareLevels.restart();notice=uiText("Play A and B again to measure.","Снова сыграй на A и B для замера.");});
        title.setInputRestrictions(48);title.setComponentID("sceneLabel");
        title.setTextToShowWhenEmpty("Scene name   /   leave blank to use the current tone",Colours::lightgrey);
        title.setColour(TextEditor::backgroundColourId,Colour(0xff151618));
        title.setIndents(10,9);addAndMakeVisible(title);
    }
    void open(){
        title.setTextToShowWhenEmpty(uiText("Scene name   /   leave blank to use the current tone","Имя сцены. Оставь пустым для имени пресета"),Colours::lightgrey);
        close.setButtonText(uiText("Done","Готово"));
        reset.setButtonText(uiText("Reset levels","Сброс уровня"));

        accent=proc.palette().accent;confirm=-1;
        for(auto* c:getChildren())c->setColour(TextButton::buttonOnColourId,accent);
        notice=uiText("Store the current tone in a slot. Click a scene name to recall it.","Сохрани звук в ячейку. Нажми название сцены для загрузки.");
        setVisible(true);toFront(false);timerCallback();if(isShowing())grabKeyboardFocus();
    }
    void visibilityChanged()override{if(isVisible())startTimerHz(12);else stopTimer();}
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey){setVisible(false);return true;}
        return false;
    }
    void resized()override{
        auto b=card();int x=b.getX(),y=b.getY(),w=b.getWidth();
        close.setBounds(x+w-105,y+18,82,33);
        title.setBounds(x+27,y+72,w-54,36);
        for(int i=0;i<4;i++){
            int t=y+125+i*52;
            take[i].setBounds(x+71,t,w-313,40);
            save[i].setBounds(x+w-229,t,102,40);clear[i].setBounds(x+w-119,t,92,40);
        }
        compare.setBounds(x+27,y+380,103,37);match.setBounds(x+140,y+380,111,37);
        reset.setBounds(x+261,y+380,126,37);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xe5101011));auto b=card();int w=b.getWidth();
        g.setColour(Colour(0xff202124));g.fillRoundedRectangle(b.toFloat(),14);
        g.setOrigin(b.getPosition());
        auto text=[&](String s,int x,int y,int width,float size,Colour c,int weight=Font::plain){
            g.setColour(c);g.setFont(FontOptions(size,weight));g.drawFittedText(s,x,y,width,28,Justification::centredLeft,1);
        };
        auto light=Colour(0xffebeae6),grey=Colour(0xffb3b3b4);
        text(uiText("SCENES","СЦЕНЫ"),26,20,140,21,accent,Font::bold);text(proc.patchName(),162,21,w-287,17,light);
        for(int i=0;i<4;i++)text("0"+String(i+1),28,131+i*52,36,19,i==proc.activeScene()?accent:grey,Font::bold);
        g.setColour(Colour(0xff424348));g.drawHorizontalLine(340,27,float(w-27));
        text(uiText("A / B    |    AUTO LEVEL","A / B    |    ВЫРАВНИВАНИЕ"),27,346,322,15,accent,Font::bold);
        const auto& m=proc.compareLevels;
        text(m.on()?uiText("Active trim   ","Поправка   ")+String(m.trim(),1)+" dB":uiText("Original levels","Исходный уровень"),404,383,w-435,15,light);
        for(int i=0;i<2;i++){
            int x=28+i*(w/2-4),bar=w/2-151;float db=m.meter(i);
            text(i?"B":"A",x,431,21,15,light,Font::bold);
            g.setColour(Colour(0xff101113));g.fillRoundedRectangle(float(x+25),440.f,float(bar),9.f,4);
            g.setColour(accent);if(db>-90)g.fillRoundedRectangle(float(x+25),440.f,float(bar)*jlimit(0.f,1.f,(db+55)/55),9.f,4);
            text(db>-90?String(db,1)+" dB":uiText("Waiting","Ожидание"),x+bar+34,431,78,14,grey);
        }
        text(uiText("Match turns down the louder slot by up to 12 dB while comparing. It never boosts the quieter one.","При сравнении громкий слот станет тише максимум на 12 дБ. Тихий останется без изменений."),27,457,w-54,14,grey);
        text(notice,27,b.getHeight()-48,w-54,15,accent);
    }
};
}
