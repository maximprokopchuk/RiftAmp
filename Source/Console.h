#pragma once
#include "HeadArt.h"
namespace rift {
// All coordinates are in the same 1536 by 1024 design space as the original head.
// Drawing and hit testing use the same geometry, including the narrowest editor.
class Console {
    using Box=Rectangle<float>;
    struct Module { int id; const char* name; int controls[3]; const char* names[3]; };
    static constexpr Module modules[]={
        {oct,"Octave",{octaveMix,-1,-1},{"Blend"}},
        {fuzz,"Fuzz",{fuzzAmount,fuzzTone,-1},{"Gain","Tone"}},
        {boost,"Overdrive",{drive,tone,level},{"Drive","Tone","Level"}},
        {phaser,"Phaser",{phaseSpeed,phaseMix,-1},{"Rate","Mix"}},
        {chorus,"Chorus",{chorusRate,chorusMix,-1},{"Rate","Mix"}},
        {delay,"Delay",{timeMs,feedback,delayMix},{"Time","Feedback","Mix"}},
        {reverb,"Reverb",{decay,damp,verbMix},{"Decay","Damping","Mix"}}
    };
    static constexpr const char* sections[]={"Pedals","Amp","Cab","EQ","FX"};
    static constexpr const char* descriptions[]={"Drive pedals","Amplifier","Cabinet","Graphic EQ","Effects"};
    static constexpr const char* selection[]={"Modern","Vintage","Open"};
    struct Slot { int id; Box box; const char* title; };
    std::vector<Slot> controls,switches;
    Processor& proc;
    bool digital=false;
    int tab=1,hot=-1;
    Colour accent,print;
    const Colour black{0xff191b1d},paper{0xffeee9d9},white{0xfff1f5f4},grey{0xffa4acb5};
    static Box centre(float x,float y,float w,float h){return {x-w/2,y-h/2,w,h};}
    static void rect(Graphics& g,Box b,Colour c,float radius=0){
        g.setColour(c);
        if(radius>0)g.fillRoundedRectangle(b,radius);else g.fillRect(b);
    }
    static void gradient(Graphics& g,Box b,Colour top,Colour bottom,float radius){
        g.setGradientFill(ColourGradient(top,0,b.getY(),bottom,0,b.getBottom(),false));
        g.fillRoundedRectangle(b,radius);
    }
    static void dot(Graphics& g,float x,float y,float r,Colour c){
        g.setColour(c);g.fillEllipse(centre(x,y,r*2,r*2));
    }
    static void line(Graphics& g,float x,float y,float xx,float yy,Colour c,float thick=1){
        g.setColour(c);g.drawLine(x,y,xx,yy,thick);
    }
    static void text(Graphics& g,Box b,const String& s,float h,Colour c,bool bold=true,
                     float space=.02f,Justification align=Justification::centred){
        g.setColour(c);
        g.setFont(Font(FontOptions(h,bold?Font::bold:Font::plain)).withExtraKerningFactor(space));
        g.drawFittedText(s,b.toNearestInt(),align,1,.65f);
    }
    String reading(int id)const{
        const auto& s=spec[id];
        if(id==gate&&proc.read(id)<=-90)return "OFF";
        return String(proc.read(id),s.step>=1?0:(id==phaseSpeed||id==chorusRate)?2:1)
               +(s.unit[0]?" ":"")+s.unit;
    }
    float norm(int id)const{return proc.pars[id]->getValue();}
    bool lit(int id)const{return proc.read(id)>.5f;}
    Box tabArea(int i)const{
        if(digital)return {24,144+i*139.f,201,119};
        return {82+i*275.f,423,271,70};
    }
    Box optionArea(int i)const{
        if(digital)return {286+i*183.f,316,177,64};
        return {974+i*156.f,207,151,78};
    }
    Box meterArea(int i)const{return {82+432.f*i,146,410,228};}
    static constexpr float faderTop=527,faderHeight=232;
public:
    HeadArt art;
    explicit Console(Processor& p):proc(p){}
    static constexpr const char* names[]={"Original","Studio","Vector"};
    static constexpr int total=3;
    Box responseArea()const{return digital?Box(862,316,212,64):Box(1083,305,244,56);}
    Box meters()const{return digital?Box(1150,18,270,69):Box(80,144,846,232);}
    void arrange(int style,int page){
        digital=style==2;tab=page;
        const int c=proc.skin.load();
        accent=proc.palette().accent;
        const Colour inks[]={Colour(0xffbe421a),Colour(0xff125c9c),Colour(0xff00684f),Colour(0xff7c3997)};
        print=inks[isPositiveAndBelow(c,4)?c:0];
        controls.clear();switches.clear();
        const float left=digital?272:73,width=digital?1228:1390;
        for(int i=0;i<4;i++)controls.push_back({i,{70+i*350.f,869,342,132},spec[i].name});
        if(tab==0||tab==4){
            const int n=tab==0?4:3;
            const float size=width/n;
            for(int i=0;i<n;++i){
                const auto& m=modules[(tab==0?0:4)+i];
                const int k=m.controls[2]>=0?3:m.controls[1]>=0?2:1;
                float x=left+size*i;
                switches.push_back({m.id,{x+8,digital?421.f:524.f,size-16,56},m.name});
                for(int j=0;j<k;j++)
                    controls.push_back({m.controls[j],{x+j*size/k,digital?486.f:591.f,size/k,digital?348.f:231.f},m.names[j]});
            }
        }else{
            int n=tab==1?7:tab==2?4:9;
            const int cabIds[]={mic,space,lowCut,highCut};
            const char* cabNames[]={"Mic B blend","Room","Low cut","High cut"};
            for(int i=0;i<n;++i){
                int id=tab==1?gain+i:tab==2?cabIds[i]:band0+i;
                controls.push_back({id,{left+i*width/n,digital?438.f:526.f,width/n,digital?397.f:301.f},
                                    tab==2?cabNames[i]:spec[id].name});
            }
            if(tab==2||tab==3)
                switches.push_back({tab==2?cabinet:eq,digital?Box(859,316,216,64):Box(1083,305,244,56),tab==2?"Cabinet":"EQ"});
        }
    }
    int hit(Point<float> p)const{
        for(auto& d:controls)if(d.box.reduced(3).contains(p)){
            if(fader(d.id)&&(p.y<faderTop-14||p.y>faderTop+faderHeight+14))continue;
            return d.id;
        }
        return -1;
    }
    int tabAt(Point<float> p)const{
        for(int i=0;i<5;++i)if(tabArea(i).contains(p))return i;
        return -1;
    }
    int optionAt(Point<float> p)const{
        if((tab==1&&!singleChannel(proc.currentHead()))||tab==2)for(int i=0;i<3;i++)if(optionArea(i).contains(p))return i;
        return -1;
    }
    int switchAt(Point<float> p)const{
        for(auto& s:switches)if(s.box.contains(p))return s.id;
        return -1;
    }
    bool fader(int id)const{return digital&&id>output;}
    float faderValue(float y)const{return jlimit(0.f,1.f,(faderTop+faderHeight-y)/faderHeight);}
    float travel(int id)const{return fader(id)?faderHeight:digital?290.f:226.f;}
    void paint(Graphics& g,int hover,const float* db){
        hot=hover;
        if(digital)vectorPanel(g,db);
        else studioPanel(g,db);
        if(g.getClipBounds().getBottom()<=395 && tab!=2 && tab!=3)return;
        for(const auto& item:switches){
            bool active=lit(item.id);
            String title=String(item.title).toUpperCase();
            if(digital){
                rect(g,item.box,active?accent:Colour(0xff272b30),6);
                text(g,item.box,title+(active?"   /   ON":"   /   OFF"),22,active?black:grey);
            }else key(g,item.box,title+(item.id==cabinet||item.id==eq?(active?"   ON":"   OFF"):""),active);
        }
        for(const auto& d:controls){
            if(digital)drawStrip(g,d);
            else drawKnob(g,d);
        }
    }
private:
    void presetStrip(Graphics& g){
        const int p=proc.getCurrentProgram();
        const Box b(470,15,596,66);
        rect(g,b,digital?Colour(0xff1d2025):Colour(0xff1a1b18),7);
        if(!digital){
            g.setColour(Colour(0xff070705));g.drawRoundedRectangle(b.reduced(1),5,4);
            line(g,479,82,1057,82,white,2);
        }
        text(g,Box(550,15,434,66),(proc.library.custom?String("U"):proc.archivedProgram()?String::fromUTF8("–"):String(p+1).paddedLeft('0',2))+"    "+proc.patchName().toUpperCase(),
             28,digital?white:accent,digital,.055f);
        for(int i:{-1,1}){
            float x=768+i*257.f;
            line(g,x-i*5,36,x+i*5,47,accent,3);
            line(g,x+i*5,46,x-i*5,58,accent,3);
        }
    }
    void mark(Graphics& g,float x,float y,Colour colour){
        for(int j=0;j<3;j++){
            const float a=x+18*j;
            Path p;p.startNewSubPath(a,y+41);p.lineTo(a+12,y);p.lineTo(a+25,y);p.lineTo(a+13,y+41);
            p.closeSubPath();g.setColour(colour);g.fillPath(p);
        }
    }
    void key(Graphics&,Box,const String&,bool);
    void studioMeter(Graphics&,int,float);
    void studioPanel(Graphics&,const float*);
    void drawKnob(Graphics&,const Slot&);
    void vectorPanel(Graphics&,const float*);
    void drawStrip(Graphics&,const Slot&);
    void mountain(Graphics&);
    Image terrain;int terrainColour=-1;
};
}
#include "Studio.h"
#include "Vector.h"
