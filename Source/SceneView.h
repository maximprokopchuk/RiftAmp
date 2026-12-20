#pragma once
#include "UiLanguage.h"
namespace rift {
class SceneView final:public Component,private Timer {
    Processor& proc;
    TextButton take[4],save[4],clear[4],close{"Done"};
    TextEditor title;
    Colour accent{0xffffa658};
    String notice;
    int confirm=-1;
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(jmin(824,getWidth()-28),jmin(400,getHeight()-26));}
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
                    title.setText({},false);notice=uiText("Stored scene ","Сцена ")+String(i+1)+uiText(". Save the preset to keep this bank."," сохранена. Сохрани пресет вместе со сценами.");
                }else notice=uiText("Choose a valid scene name.","Проверь название сцены.");
            });
            install(clear[i],"clear"+String(i),[this,i]{
                if(confirm==i){proc.clearScene(i);confirm=-1;notice=uiText("Scene cleared.","Сцена очищена.");}
                else{confirm=i;notice=uiText("Press Confirm to clear scene ","Нажми «Точно?», чтобы очистить сцену ")+String(i+1)+".";}
            });
        }
        install(close,"closeScenes",[this]{setVisible(false);});
        title.setInputRestrictions(48);title.setComponentID("sceneLabel");
        title.setTextToShowWhenEmpty("Scene name   /   leave blank to use the current tone",Colours::lightgrey);
        title.setColour(TextEditor::backgroundColourId,Colour(0xff151618));
        title.setIndents(10,9);addAndMakeVisible(title);
    }
    void open(){
        title.setTextToShowWhenEmpty(uiText("Scene name   /   leave blank to use the current tone","Имя сцены. Оставь пустым для имени пресета"),Colours::lightgrey);
        close.setButtonText(uiText("Done","Готово"));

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
        text(notice,27,b.getHeight()-48,w-54,15,accent);
    }
};
}
