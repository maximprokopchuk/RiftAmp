#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace rift {
// Positions refer to slots along the route. Selection and bypass always refer to
// block IDs, so a change of order never silently changes the selected effect.
class ChainView final : public juce::Component, private juce::Timer {
    using Box=juce::Rectangle<float>;
    using Point=juce::Point<float>;
    using Colour=juce::Colour;
    using Graphics=juce::Graphics;
    using String=juce::String;
    using Order=std::array<int,12>;
    static constexpr Order original{0,1,2,3,4,5,6,7,8,9,10,11};
    static constexpr const char* names[]={
        "Gate","Transpose","Octave","Phaser","Fuzz","Overdrive",
        "Amp / NAM","Cab / IR","EQ","Chorus","Delay","Reverb"
    };
    static constexpr float width=960,height=626;
    enum Action { resetOrder,closeView,earlier,later,bypass,editBlock,numActions };
    struct Palette {
        Colour accent,ink,muted,edge,background,panel,raised,dark;
    } colours;
    static Box centred(Point p,float w,float h){return {p.x-w/2,p.y-h/2,w,h};}
    static void label(Graphics& g,Box b,const String& s,float h,Colour c,bool bold=true,
                      int align=juce::Justification::centred,float spacing=.01f){
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(h,bold?juce::Font::bold:juce::Font::plain))
                             .withExtraKerningFactor(spacing));
        g.drawFittedText(s,b.toNearestInt(),juce::Justification(align),1,.8f);
    }
    static void stroke(Graphics& g,const juce::Path& path,float thickness){
        g.strokePath(path,juce::PathStrokeType(thickness,juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    }
    static void arrow(Graphics& g,Point p,Point direction,float radius,float thickness){
        const Point normal{-direction.y,direction.x};
        juce::Path path;
        path.startNewSubPath(p+(normal-direction)*radius);
        path.lineTo(p);
        path.lineTo(p-(normal+direction)*radius);
        stroke(g,path,thickness);
    }
    class ActionButton final : public juce::TextButton {
    public:
        Action type{};
        Palette colours;
        void paintButton(Graphics& g,bool hovered,bool pressed) override {
            const bool solid=type==editBlock;
            const auto b=getLocalBounds().toFloat();
            const auto h=b.getHeight();
            const auto focused=hasKeyboardFocus(false);
            auto text=solid?colours.dark:colours.ink;
            auto bg=solid?colours.accent:colours.raised;
            if(pressed||hovered)bg=bg.interpolatedWith(solid?colours.ink:colours.accent,pressed?.34f:.14f);
            g.setColour(bg);
            g.fillRoundedRectangle(b,7);
            g.setColour(focused?colours.ink:solid||hovered?colours.accent:colours.edge);
            g.drawRoundedRectangle(b.reduced(1),7,focused?2.f:1.f);
            auto caption=b;
            g.setColour(text);
            if(type==earlier||type==later){
                const bool left=type==earlier;
                const float offset=h*.49f;
                const Point tip(left?offset*.7f:b.getWidth()-offset*.7f,h/2);
                const Point dir(left?-1.f:1.f,0.f);
                g.drawLine(juce::Line<float>(tip,tip-dir*(h*.27f)),h*.044f);
                arrow(g,tip,dir,h*.115f,h*.044f);
                if(left)caption.removeFromLeft(offset);
                else caption.removeFromRight(offset);
            }
            if(type==closeView){
                const auto p=b.getCentre();
                const float r=h*.165f;
                g.drawLine(p.x-r,p.y-r,p.x+r,p.y+r,h*.05f);
                g.drawLine(p.x-r,p.y+r,p.x+r,p.y-r,h*.05f);
            }else label(g,caption,getButtonText(),h*(type==resetOrder?.41f:.39f),text);
        }
        void enable(bool yes){setEnabled(yes);setAlpha(yes?1.f:.46f);}
    };
    std::array<ActionButton,numActions> buttons;
    Order order=original;
    std::array<bool,12> enabled{};
    int selected=6,hover=-1,pressed=-1,target=-1;
    bool onPower=false,downOnPower=false,dragging=false,valid=true;
    Point pointer{},dragOffset{};

    float scale()const{
        return juce::jmax(.01f,juce::jmin((getWidth()-20.f)/width,(getHeight()-16.f)/height));
    }
    Point origin()const{return {(getWidth()-width*scale())*.5f,(getHeight()-height*scale())*.5f};}
    Point local(const juce::MouseEvent& e)const{return (e.position-origin())/scale();}
    static Box slot(int position){
        const int row=position/4,col=row==1?3-position%4:position%4;
        return {82.f+208*col,99.f+143*row,172.f,111.f};
    }
    static Box powerButton(Box b){return {b.getRight()-45,b.getY(),45,42};}
    static int slotAt(Point p,float extra=0.f){
        for(int i=0;i<12;i++)if(slot(i).expanded(extra).contains(p))return i;
        return -1;
    }
    static bool isPermutation(const Order& proposed){
        unsigned seen=0;
        for(int id:proposed){
            if(!juce::isPositiveAndBelow(id,12)||(seen&(1u<<id)))return false;
            seen|=1u<<id;
        }
        return true;
    }
    int selectedPosition()const{
        return int(std::find(order.begin(),order.end(),selected)-order.begin());
    }
    void cancelDrag(){
        pressed=target=-1;
        downOnPower=dragging=false;
        setMouseCursor(juce::MouseCursor::NormalCursor);
    }
    void updateButtons(){
        const int i=selectedPosition();
        buttons[earlier].enable(valid&&i>0&&bool(moveBlock));
        buttons[later].enable(valid&&i<11&&bool(moveBlock));
        buttons[resetOrder].enable(bool(reset)&&(!valid||order!=original));
        buttons[bypass].setButtonText(enabled[selected]?"Bypass":"Enable");
        buttons[bypass].enable(valid&&bool(toggle));
        buttons[editBlock].enable(valid&&bool(edit));
        repaint();
    }
    void refresh(bool force=false){
        auto incoming=readOrder?readOrder():original;
        bool ok=isPermutation(incoming);
        if(!ok)incoming=original;
        std::array<bool,12> states{};
        for(int i=0;i<12;i++)states[i]=active&&active(i);
        if(incoming!=order||valid!=ok){
            cancelDrag();
            order=incoming;
            valid=ok;
            force=true;
        }
        if(force||states!=enabled){
            enabled=states;
            updateButtons();
        }
    }
    void timerCallback()override{refresh();}
    void select(int id){selected=id;updateButtons();}
    void move(int delta){
        refresh();
        int from=selectedPosition(),to=from+delta;
        if(!valid||!moveBlock||!juce::isPositiveAndBelow(to,12))return;
        moveBlock(from,to);
        refresh(true);
    }
    void flip(){
        if(valid&&toggle){toggle(selected);refresh(true);}
    }
    void editSelection(){
        if(!valid||!edit)return;
        setVisible(false);edit(selected);
    }
    void trackHover(Point p){
        int pos=slotAt(p);
        bool power=pos>=0&&powerButton(slot(pos)).contains(p);
        if(hover!=pos||onPower!=power){hover=pos;onPower=power;repaint();}
        setMouseCursor(pos<0?juce::MouseCursor::NormalCursor:
                       power?juce::MouseCursor::PointingHandCursor:juce::MouseCursor::DraggingHandCursor);
    }

    // Each glyph is drawn in a 48 by 36 space, independent of editor scale.
    static void icon(Graphics& g,int id,Point centre,Colour ink){
        Graphics::ScopedSaveState save(g);
        g.addTransform(juce::AffineTransform::translation(centre.x-24,centre.y-18));
        g.setColour(ink);
        juce::Path path;
        auto segment=[&](float x,float y,float x2,float y2){
            path.startNewSubPath(x,y);path.lineTo(x2,y2);
        };
        auto dot=[&](float x,float y,float r){g.fillEllipse(x-r,y-r,2*r,2*r);};
        switch(id){
            case 0:
                for(int i=0;i<9;i++){
                    static constexpr float h[]={2,5,3,7,16,10,6,12,4};
                    segment(4+5*i,18-h[i],4+5*i,18+h[i]);
                }
                break;
            case 1:
                segment(13,32,13,4);arrow(g,{13,4},{0,-1},8,2.7f);
                segment(35,4,35,32);arrow(g,{35,32},{0,1},8,2.7f);
                break;
            case 2:
                for(float y:{10.f,26.f}){
                    path.startNewSubPath(3,y);
                    for(int i=1;i<=42;i++)path.lineTo(3+i,y-6.5f*std::sin(i*(y==10?.2992f:.1496f)));
                }
                break;
            case 3:
                for(int i=0;i<3;i++){
                    float y=7+11*i;
                    path.startNewSubPath(3,y);
                    path.cubicTo(17,y+14,31,y-14,45,y);
                }
                break;
            case 4:
                path.startNewSubPath(2,23);
                for(int i=0;i<3;i++){
                    path.lineTo(13+14*i,5);path.lineTo(7+14*i,31);
                }
                path.lineTo(46,12);
                break;
            case 5:
                segment(4,28,12,28);path.cubicTo(23,28,23,8,35,8);path.lineTo(44,8);
                segment(4,17,14,17);segment(34,19,44,19);
                segment(24,2,24,7);segment(24,29,24,34);
                break;
            case 6:
                path.addRoundedRectangle(2,7,44,27,4);
                path.addRoundedRectangle(15,2,18,5,2);
                segment(3,21,45,21);
                for(int i=0;i<4;i++)dot(9+i*10,27.5f,1.9f);
                break;
            case 7:
                path.addRoundedRectangle(7,1,34,34,4);
                for(int i=0;i<4;i++)path.addEllipse(12+(i%2)*14,6+(i/2)*14,10,10);
                break;
            case 8:
                for(int i=0;i<4;i++){
                    float x=6+12*i,y=8+(i*11)%21;
                    segment(x,3,x,y-4);segment(x,y+4,x,33);segment(x-4,y,x+4,y);
                }
                break;
            case 9:
                for(int i=0;i<3;i++){
                    path.startNewSubPath(3,18);
                    path.cubicTo(14,18-(i+1)*16,34,18+(i+1)*16,45,18);
                }
                break;
            case 10:
                for(int i=0;i<5;i++){
                    float x=4+10*i,h=15-3*i;
                    g.setColour(ink.withMultipliedAlpha(1-i*.14f));
                    g.fillRoundedRectangle(x-2,18-h,4,h*2,2);
                }
                break;
            case 11:
                dot(5,18,3);
                for(int i=0;i<4;i++){
                    float x=11+8*i,r=5+3.4f*i;
                    path.startNewSubPath(x,18-r);path.quadraticTo(x+r*.96f,18,x,18+r);
                }
                break;
        }
        g.setColour(ink);stroke(g,path,2.5f);
    }

    void block(Graphics& g,int position,int id,Box b,bool floating=false){
        const bool current=id==selected,lit=enabled[id];
        const bool over=!dragging&&position==hover;
        const auto& c=colours;
        const auto surface=current?c.panel.interpolatedWith(c.accent,.14f):lit||over?c.raised:c.panel;
        const auto edge=current?c.accent:over?c.muted:c.edge;
        g.setColour(juce::Colours::black.withAlpha(floating?.55f:.35f));
        g.fillRoundedRectangle(b.translated(0,floating?8:4),12);
        g.setGradientFill(juce::ColourGradient(surface.brighter(.045f),0,b.getY(),
                                              surface.darker(.14f),0,b.getBottom(),false));
        g.fillRoundedRectangle(b,12);
        g.setColour(edge);g.drawRoundedRectangle(b,12,current?2.3f:1.3f);
        const auto fg=lit?c.accent:c.muted;
        label(g,{b.getX()+10,b.getY()+7,28,24},String(position+1).paddedLeft('0',2),
              16,current?c.accent:c.muted);
        const Point power=powerButton(b).getCentre();
        if(lit||(over&&onPower)){
            g.setColour(fg.withAlpha(over&&onPower?.31f:.13f));
            g.fillEllipse(centred(power,28,28));
        }
        g.setColour(fg);
        juce::Path ring;
        ring.addCentredArc(power.x,power.y,7.3f,7.3f,0,.62f,5.663185f,true);
        ring.startNewSubPath(power.x,power.y-9);ring.lineTo(power.x,power.y);
        stroke(g,ring,2.1f);
        if(id==6&&originMark.isValid())
            g.drawImageWithin(originMark,int(b.getCentreX())-37,int(b.getY())+30,74,26,juce::RectanglePlacement::centred);
        else icon(g,id,{b.getCentreX(),b.getY()+43},fg);
        label(g,{b.getX()+4,b.getY()+68,b.getWidth()-8,32},names[id],21,
              current||lit||over?c.ink:c.muted);
    }

    void cable(Graphics& g,Point from,Point to){
        const auto direction=(to-from)/to.getDistanceFrom(from);
        g.setColour(colours.accent.withAlpha(.63f));
        g.drawLine(juce::Line<float>(from,to),2);
        g.setColour(colours.accent);
        arrow(g,(from+to)*.5f+direction*3.f,direction,5,2.5f);
    }
    void jack(Graphics& g,Point p,const char* name){
        g.setColour(colours.edge);g.fillEllipse(centred(p,29,29));
        g.setColour(colours.dark);g.fillEllipse(centred(p,22,22));
        g.setColour(colours.accent);g.drawEllipse(centred(p,18,18),2.1f);
        g.fillEllipse(centred(p,7,7));
        label(g,centred(p.translated(0,29),70,22),name,14,colours.muted,true,
              juce::Justification::centred,.09f);
    }
    void paintRoute(Graphics& g){
        const Point input(39,slot(0).getCentreY()),output(921,slot(11).getCentreY());
        cable(g,input.translated(12,0),{slot(0).getX(),input.y});jack(g,input,"IN");
        cable(g,{slot(11).getRight(),output.y},output.translated(-12,0));jack(g,output,"OUT");
        for(int i=0;i<11;i++){
            Box a=slot(i),b=slot(i+1);
            if(i%4==3)cable(g,{a.getCentreX(),a.getBottom()},{b.getCentreX(),b.getY()});
            else if(i/4==1)cable(g,{a.getX(),a.getCentreY()},{b.getRight(),b.getCentreY()});
            else cable(g,{a.getRight(),a.getCentreY()},{b.getX(),b.getCentreY()});
        }
        auto preview=order;
        const bool moving=dragging&&target>=0;
        if(moving){
            const int direction=target>pressed?1:-1;
            for(int i=pressed;i!=target;i+=direction)preview[i]=order[i+direction];
            preview[target]=selected;
        }
        for(int i=0;i<12;i++){
            Box b=slot(i);
            if(moving&&target==i){
                g.setColour(colours.accent.withAlpha(.10f));g.fillRoundedRectangle(b,12);
                g.setColour(colours.accent);g.drawRoundedRectangle(b,12,2);
            }else block(g,i,preview[i],b);
        }
        if(moving)block(g,target,selected,slot(pressed).withCentre(pointer+dragOffset),true);
    }
public:
    std::function<Order()> readOrder;
    juce::Image originMark;
    std::function<void(int,int)> moveBlock;
    std::function<bool(int)> active;
    std::function<void(int)> toggle,edit;
    std::function<void()> reset;

    ChainView(){
        setComponentID("chain");setTitle("Signal chain");
        setWantsKeyboardFocus(true);
        const char* labels[]={"Reset order","Close","Earlier","Later","Bypass","Edit block"};
        const char* ids[]={"resetOrder","closeChain","earlier","later","bypass","edit"};
        const char* tips[]={"Restore the original block order","Close (Esc)",
                            "Move one position earlier (Left arrow)","Move one position later (Right arrow)",
                            "Toggle the selected effect (Space)","Edit the selected effect (Enter)"};
        for(int i=0;i<numActions;i++){
            auto& b=buttons[i];
            b.type=Action(i);b.setComponentID(ids[i]);
            b.setButtonText(labels[i]);b.setTooltip(tips[i]);
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            addAndMakeVisible(b);
        }
        buttons[resetOrder].onClick=[this]{if(reset)reset();refresh(true);};
        buttons[closeView].onClick=[this]{setVisible(false);};
        buttons[earlier].onClick=[this]{move(-1);};
        buttons[later].onClick=[this]{move(1);};
        buttons[bypass].onClick=[this]{flip();};
        buttons[editBlock].onClick=[this]{editSelection();};
        applyTheme(Theme::get(0));
    }
    void applyTheme(const Theme& theme){
        colours={theme.accent,theme.text,theme.tint(0xffbeb4a6),theme.tint(0xff514942),
                 theme.background,theme.tint(0xff201d1b),theme.tint(0xff332d28),theme.tint(0xff0f0d0c)};
        for(auto& button:buttons){button.colours=colours;button.repaint();}
        repaint();
    }
    void open(){
        setVisible(true);toFront(false);
        if(isShowing())grabKeyboardFocus();
        refresh(true);
    }
    void visibilityChanged()override{
        cancelDrag();hover=-1;
        if(isVisible()){refresh(true);startTimerHz(15);}
        else stopTimer();
    }
    void resized()override{
        cancelDrag();
        const Box bounds[]={{704,20,155,42},{873,20,49,42},{339,548,123,49},
                            {472,548,123,49},{623,548,128,49},{762,548,160,49}};
        for(int i=0;i<numActions;i++)
            buttons[i].setBounds((bounds[i]*scale()).translated(origin().x,origin().y).toNearestInt());
    }
    void paint(Graphics& g)override{
        const auto& c=colours;
        g.fillAll(Colour(0xd0060505));
        g.addTransform(juce::AffineTransform::scale(scale()).translated(origin().x,origin().y));
        const Box panel(0,0,width,height);
        g.setColour(c.background);g.fillRoundedRectangle(panel,20);
        g.setColour(c.panel);g.fillRoundedRectangle(panel.withHeight(82),20);
        g.fillRect(0.f,50.f,width,32.f);
        g.fillRoundedRectangle(panel.withTop(520),20);g.fillRect(0.f,520.f,width,43.f);
        g.setColour(c.edge);g.drawRoundedRectangle(panel,20,1.5f);
        g.drawLine(0,82,width,82);g.drawLine(0,520,width,520);
        using J=juce::Justification;
        label(g,{38,16,248,48},"SIGNAL CHAIN",27,c.ink,true,J::centredLeft,.08f);
        String guide=valid?"Drag blocks to reorder. Double-click to edit.":"Invalid order. Reset to restore the route.";
        if(dragging)guide=target>=0?"Release to place the block.":"Release to cancel.";
        label(g,{291,15,394,52},guide,17,c.muted,false,J::centredLeft);
        paintRoute(g);
        const int pos=dragging&&target>=0?target:selectedPosition();
        label(g,{38,537,286,29},String(pos+1).paddedLeft('0',2)+(enabled[selected]?"    /    ACTIVE":"    /    BYPASSED"),
              15,enabled[selected]?c.accent:c.muted,true,J::centredLeft,.11f);
        label(g,{37,561,288,42},names[selected],29,c.ink,true,J::centredLeft);
    }
    void mouseMove(const juce::MouseEvent& e)override{trackHover(local(e));}
    void mouseExit(const juce::MouseEvent&)override{hover=-1;repaint();}
    void mouseDown(const juce::MouseEvent& e)override{
        if(isShowing())grabKeyboardFocus();
        refresh();
        auto p=local(e);
        if(!Box(0,0,width,height).contains(p)){setVisible(false);return;}
        pressed=slotAt(p);
        if(pressed<0||!valid){cancelDrag();return;}
        select(order[pressed]);
        downOnPower=powerButton(slot(pressed)).contains(p);
        dragOffset=slot(pressed).getCentre()-p;
        if(e.getNumberOfClicks()>1&&!downOnPower){cancelDrag();editSelection();}
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(pressed<0||downOnPower||!moveBlock)return;
        if(!dragging&&e.getDistanceFromDragStart()<4)return;
        dragging=true;pointer=local(e);target=slotAt(pointer,15.f);repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        if(pressed<0)return;
        const auto p=local(e);
        const int from=pressed,to=slotAt(p,15.f);
        const bool shouldMove=dragging&&to>=0&&from!=to;
        const bool shouldFlip=downOnPower&&powerButton(slot(from)).contains(p);
        // A host can recall a different route before the mouse is released.
        // refresh() cancels that stale gesture even if the selected ID stayed put.
        refresh();
        if(pressed<0)return;
        cancelDrag();
        if(shouldMove)move(to-from);
        if(shouldFlip)flip();
        trackHover(p);repaint();
    }
    bool keyPressed(const juce::KeyPress& k)override{
        using Key=juce::KeyPress;
        if(k==Key::escapeKey){
            if(dragging){cancelDrag();repaint();}else setVisible(false);
            return true;
        }
        if(pressed>=0)return false;
        if(k==Key::returnKey){editSelection();return true;}
        if(k==Key::spaceKey){flip();return true;}
        if(k==Key::leftKey||k==Key::rightKey){move(k==Key::leftKey?-1:1);return true;}
        if(k==Key::upKey||k==Key::downKey){
            select(order[juce::jlimit(0,11,selectedPosition()+(k==Key::upKey?-1:1))]);
            return true;
        }
        return false;
    }
};
}
