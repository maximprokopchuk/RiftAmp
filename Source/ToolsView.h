#pragma once
namespace rift {
class ToolsView final:public Component {
    struct Tool {int id;const char* title;const char* detail;};
    static constexpr Tool entries[]={
        {11,"Signal graph","Drag blocks and split paths"},
        {4,"Parallel amps","Mix paths in Advanced"},
        {1,"Pedalboard","Add or reorder effects"},
        {12,"Master EQ","Spectrum and dynamics"},
        {16,"NAM library","Search and compare"},
        {2,"Power stage","Tubes and response"},
        {15,"Iron","Supply and transformer"},
        {3,"Microphones","Choose and place A / B"},
        {14,"Room","Reflections and space"},
        {9,"Diagnostics","CPU and audio latency"},
        {10,"Stage","Songs and footswitches"},
        {8,"Scenes","Store and recall four scenes"},
        {6,"Preset library","Save and import tones"},
        {5,"Drum editor","Kit and pattern grid"},
        {13,"Drum song","Arrange and export MIDI"}
    };
    class Tile final:public TextButton {
    public:
        String detail;
        const Theme* palette=&Theme::get(0);
        void paintButton(Graphics& g,bool hover,bool down)override{
            auto r=getLocalBounds().toFloat();
            g.setColour(palette->tint(0xff2a2a2c).interpolatedWith(palette->accent,down?.22f:hover?.12f:0.f));
            g.fillRoundedRectangle(r,7.f);
            if(hover||hasKeyboardFocus(true)){
                g.setColour(palette->accent);g.drawRoundedRectangle(r.reduced(.7f),7.f,1.3f);
            }
            auto area=getLocalBounds().reduced(12,5);
            g.setColour(palette->text.withAlpha(isEnabled()?1.f:.50f));
            g.setFont(FontOptions(18.f,Font::bold));g.drawText(getButtonText(),area.removeFromTop(area.getHeight()/2+2),Justification::centredLeft);
            g.setColour(palette->text.withAlpha(isEnabled()?.72f:.52f));
            g.setFont(FontOptions(14.f));g.drawFittedText(detail,area,Justification::centredLeft,1,.85f);
        }
    };
    Tile tiles[15];
    TextButton close{"Done"},updates{"GitHub releases"};
    const Theme* palette=&Theme::get(0);
    Rectangle<int> card()const{return getLocalBounds().withSizeKeepingCentre(jmin(850,getWidth()-20),jmin(620,getHeight()-20));}
    void select(int id){setVisible(false);if(chosen)chosen(id);}
public:
    std::function<void(int)> chosen;
    ToolsView(){
        setComponentID("toolsView");setTitle("Tools");setWantsKeyboardFocus(true);
        for(int i=0;i<15;i++){
            const auto& t=entries[i];auto& button=tiles[i];
            button.setComponentID("tool"+String(t.id));button.setButtonText(t.title);button.detail=t.detail;
            button.setTitle(t.title);button.setDescription(t.detail);
            button.onClick=[this,i]{select(entries[i].id);};
            addAndMakeVisible(button);
        }
        close.onClick=[this]{setVisible(false);};updates.onClick=[this]{select(7);};
        addAndMakeVisible(close);addAndMakeVisible(updates);
    }
    void open(const Theme& theme,bool advanced){
        palette=&theme;
        for(auto& t:tiles)t.palette=palette;
        tiles[1].setEnabled(advanced);
        for(auto* b:{&close,&updates}){
            b->setColour(TextButton::buttonColourId,theme.tint(0xff322f2c));
            b->setColour(TextButton::textColourOffId,theme.text);
        }
        setVisible(true);toFront(false);if(isShowing())grabKeyboardFocus();repaint();
    }
    bool keyPressed(const KeyPress& k)override{if(k!=KeyPress::escapeKey)return false;setVisible(false);return true;}
    void mouseDown(const MouseEvent& e)override{if(!card().contains(e.getPosition()))setVisible(false);}
    void resized()override{
        auto b=card().reduced(18,16);
        auto head=b.removeFromTop(36);
        close.setBounds(head.removeFromRight(82));head.removeFromRight(10);updates.setBounds(head.removeFromRight(143));
        b.removeFromTop(52);
        int w=(b.getWidth()+10)/3,h=(b.getHeight()+10)/5;
        for(int i=0;i<15;i++)tiles[i].setBounds(b.getX()+w*(i/5),b.getY()+h*(i%5),w-10,h-10);
    }
    void paint(Graphics& g)override{
        auto b=card();
        g.fillAll(Colour(0xce000000));g.setColour(palette->tint(0xff161617));g.fillRoundedRectangle(b.toFloat(),14);
        g.setColour(palette->tint(0xff48474a));g.drawRoundedRectangle(b.toFloat(),14,1);
        g.setColour(palette->text);g.setFont(FontOptions(23.f,Font::bold));
        g.drawText("RIFT   /   TOOLS",b.getX()+19,b.getY()+16,260,36,Justification::centredLeft);
        g.setFont(FontOptions(15.f,Font::bold));g.setColour(palette->accent);
        const char* names[]={"SIGNAL","AMP  &  ROOM","PERFORMANCE"};
        for(int i=0;i<3;i++){
            auto area=tiles[i*5].getBounds().translated(1,-38).withHeight(30);
            g.drawText(names[i],area,Justification::centredLeft);
        }
    }
};
}
