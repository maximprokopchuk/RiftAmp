#pragma once
#include "UiLanguage.h"
#include "GraphGear.h"

namespace rift {
// All skins share this navigation. Hardware below it can change independently.
class NavKey final : public juce::TextButton {
public:
    enum Face { Action, Mode, Section, Link, Switch, Gear, Power, History, Arrow, Map, Choice, Effect };
    Face face=Action;
    int index=-1;
    juce::String kicker;
    ParallelState* lane=nullptr;
    // The host can restore a different head and request an immediate editor
    // snapshot before the next timer tick. Paint from the same head as the face.
    const int* liveHead=nullptr;
    explicit NavKey(const char* id="", Face f=Action):TextButton(id),face(f){
        setComponentID(id);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    // Driven by the editor's existing 30 Hz timer. Hover never changes state.
    void advancePower(){
        const float target=getToggleState()?1.f:0.f;
        if(powerPosition<0)powerPosition=target;
        if(powerPosition==target)return;
        powerPosition+=std::clamp(target-powerPosition,-.2f,.2f);
        repaint();
    }
    void applyTheme(const Theme& theme){
        accent=theme.accent;foreground=theme.text;bg=theme.tint(0xff171616);
        repaint();
    }
    void paintButton(juce::Graphics& g,bool hover,bool down)override{
        const bool active=getToggleState(),focus=hover||hasKeyboardFocus(false);
        auto b=getLocalBounds().toFloat().reduced(.7f);
        const float h=b.getHeight(),w=b.getWidth(),r=h*.16f;
        const auto lit=down?accent.brighter(.16f):accent;
        auto col=active||focus?lit:foreground;
        if(!isEnabled())col=col.withAlpha(.4f);
        g.setColour(col);
        if(face==Arrow){
            const auto c=b.getCentre();
            const auto dx=h*(index?.105f:-.105f);
            g.drawLine(c.x-dx,c.y-h*.19f,c.x+dx,c.y,1.8f);
            g.drawLine(c.x-dx,c.y+h*.19f,c.x+dx,c.y,1.8f);
            return;
        }
        if(face==History){
            const auto centre=b.getCentre();
            const auto unit=h*.23f;
            juce::Path arrow;
            arrow.startNewSubPath(-.4f,-1.f);
            arrow.lineTo(-1.15f,-.3f);arrow.lineTo(-.4f,.4f);
            arrow.startNewSubPath(-1.15f,-.3f);
            arrow.lineTo(.46f,-.3f);arrow.cubicTo(1.34f,-.3f,1.34f,.93f,.46f,.93f);
            arrow.lineTo(-.1f,.93f);
            arrow.applyTransform(juce::AffineTransform::scale(index==1?-unit:unit,unit).translated(centre.x,centre.y));
            g.setColour(col);
            g.strokePath(arrow,juce::PathStrokeType(h*.076f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
            return;
        }
        if(face==Power){
            const auto ink=active?juce::Colour(0xff9bebba):juce::Colour(0xffffa181);
            const auto track=b.withSizeKeepingCentre(w*.84f,h*.43f).translated(0,-h*.19f);
            g.setColour(ink.withAlpha(active?.34f:.12f));
            g.fillRoundedRectangle(track,track.getHeight()*.5f);
            g.setColour(focus?juce::Colours::white:ink);
            g.drawRoundedRectangle(track,track.getHeight()*.5f,focus?1.8f:1.1f);
            const float p=powerPosition<0?(active?1.f:0.f):powerPosition;
            const float x=track.getX()+track.getHeight()*.5f+(track.getWidth()-track.getHeight())*p*p*(3-2*p);
            const float d=track.getHeight()*(down?.58f:.76f);
            g.setColour(ink);
            g.fillEllipse(x-d*.5f,track.getCentreY()-d*.5f,d,d);
            g.setFont(juce::FontOptions(juce::jmax(10.f,h*.31f),juce::Font::bold));
            g.drawFittedText(active?uiText("ON","ВКЛ"):uiText("OFF","ВЫКЛ"),b.removeFromBottom(h*.4f).toNearestInt(),juce::Justification::centred,1);
            return;
        }
        if(face==Gear){
            const auto c=b.getCentre();
            float rad=h*.26f;
            {
                for(int i=0;i<8;i++){
                    const float a=i*juce::MathConstants<float>::pi*.25f;
                    g.drawLine({c.getPointOnCircumference(rad*.95f,a),c.getPointOnCircumference(rad*1.25f,a)},h*.088f);
                }
                g.drawEllipse(b.withSizeKeepingCentre(2*rad,2*rad),h*.066f);
                g.drawEllipse(b.withSizeKeepingCentre(rad*.77f,rad*.77f),h*.056f);
            }
            return;
        }
        if(face==Mode&&active){
            g.setGradientFill(juce::ColourGradient(lit.brighter(.2f),0,0,lit.darker(.08f),0,h,false));
            g.fillRoundedRectangle(b,r);col=juce::Colour(0xff140f0b);
        }else if((face!=Action&&face!=Section)||focus||down){
            g.setColour(focus||active?lit.withAlpha(down?.26f:.11f):bg);
            g.fillRoundedRectangle(b,r);
            if(face!=Action){
                g.setColour((focus||active?lit:foreground).withAlpha(focus?.66f:active?.43f:.16f));
                g.drawRoundedRectangle(b,r,1.f);
            }
        }
        if(face==Choice){
            const auto chevron=b.removeFromRight(h*.65f).getCentre();
            g.setColour(lit);
            g.drawLine(chevron.x-h*.1f,chevron.y-h*.05f,chevron.x,chevron.y+h*.05f,1.6f);
            g.drawLine(chevron.x+h*.1f,chevron.y-h*.05f,chevron.x,chevron.y+h*.05f,1.6f);
            b.removeFromLeft(h*.22f);
            g.setFont(juce::FontOptions(juce::jmax(9.f,h*.27f),juce::Font::bold).withKerningFactor(.06f));
            b.removeFromTop(h*.06f);
            g.drawFittedText(kicker,b.removeFromTop(h*.36f).toNearestInt(),juce::Justification::centredLeft,1);
            g.setColour(foreground);
            g.setFont(juce::FontOptions(juce::jmax(11.f,h*.4f),juce::Font::bold));
            g.drawFittedText(liveHead?headNames[*liveHead]:getButtonText(),b.removeFromTop(h*.48f).toNearestInt(),juce::Justification::centredLeft,1,.86f);
            return;
        }
        if(face==Section){
            if(active){
                g.setColour(accent.withAlpha(.08f));g.fillRoundedRectangle(b,r);
                g.setColour(accent);g.fillRect(b.removeFromBottom(h*.055f));
            }
            auto square=b.removeFromLeft(h*.89f);
            if(lane)graph::hardware(g,square.reduced(2,h*.14f),*lane,index);
        }
        if(face==Map){
            auto c=b.removeFromLeft(h).getCentre();
            g.setColour(lit);
            const float size=h*.14f;
            for(int i=-1;i<=1;i++){
                const float x=c.x+i*h*.263f;
                g.fillRoundedRectangle(x-size*.5f,c.y-size*.5f,size,size,size*.2f);
                if(i<1)g.drawLine(x,c.y,x+h*.263f,c.y,1.3f);
            }
        }
        if(face==Effect){
            auto c=b.removeFromLeft(h*.65f).getCentre();
            g.setColour(active?lit:foreground.withAlpha(.4f));
            if(active)g.fillEllipse(c.x-h*.1f,c.y-h*.1f,h*.2f,h*.2f);
            else g.drawEllipse(c.x-h*.1f,c.y-h*.1f,h*.2f,h*.2f,1.f);
        }
        g.setColour(col);
        g.setFont(juce::FontOptions(juce::jmax(10.f,h*(face==Section?.42f:.45f)),juce::Font::bold));
        g.drawFittedText(getButtonText(),b.reduced(3,0).toNearestInt(),juce::Justification::centred,1,.72f);
    }
private:
    float powerPosition=-1;
    juce::Colour accent{0xffffa843},foreground{0xffe6e2d9},bg{0xff171616};
};
}
