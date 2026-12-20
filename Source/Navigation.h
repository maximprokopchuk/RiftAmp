#pragma once
#include "UiLanguage.h"
#include "GraphGear.h"

namespace rift {
// All skins share this navigation. Hardware below it can change independently.
class NavKey final : public juce::TextButton {
public:
    enum Face { Action, Mode, Section, Link, Switch, Block, Logo, Gear, Power, History };
    Face face=Action;
    int index=-1;
    ParallelState* lane=nullptr;
    // The host can restore a different head and request an immediate editor
    // snapshot before the next timer tick. Paint from the same head as the face.
    const int* liveHead=nullptr;
    static juce::String headCaption(const juce::String& name){return name+"    "+juce::String::fromUTF8("▾");}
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
        }else if(face==Link||face==Mode||face==Switch||focus||down){
            g.setColour(focus||active?lit.withAlpha(down?.26f:.11f):bg);
            g.fillRoundedRectangle(b,r);
            if(face!=Action){
                g.setColour((focus||active?lit:foreground).withAlpha(focus?.66f:active?.43f:.16f));
                g.drawRoundedRectangle(b,r,1.f);
            }
        }
        if(face==Block||face==Section){
            if(active){
                g.setColour(accent.withAlpha(.06f));g.fillRect(b);
                g.setColour(accent);g.fillRect(b.removeFromBottom(h*.049f));
            }
            if(face==Section||w>=h*1.35f){
                auto icon=juce::jmin(w*.37f,h*.77f);
                auto square=b.removeFromLeft(icon);
                if(lane)graph::hardware(g,square.reduced(2,h*.14f),*lane,index);
            }
            if(face==Block){
                g.setColour(foreground.withAlpha(.5f));
                const auto arrow=b.removeFromRight(h*.2f).getCentre();
                g.drawLine(arrow.x-2,arrow.y-3,arrow.x+1,arrow.y,1.3f);
                g.drawLine(arrow.x+1,arrow.y,arrow.x-2,arrow.y+3,1.3f);
            }
        }
        g.setColour(col);
        g.setFont(juce::FontOptions(juce::jmax(10.f,h*(face==Section?.39f:face==Block?.34f:.46f)),juce::Font::bold));
        g.drawFittedText(liveHead?headCaption(headNames[*liveHead]):getButtonText(),b.reduced(2,0).toNearestInt(),juce::Justification::centred,1,.65f);
    }
private:
    float powerPosition=-1;
    juce::Colour accent{0xffffa843},foreground{0xffe6e2d9},bg{0xff171616};
};
}
