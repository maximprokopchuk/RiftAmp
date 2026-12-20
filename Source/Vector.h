#pragma once
namespace rift {
// A decorative wireframe, generated once per accent colour on the message thread.
inline void Console::mountain(Graphics& g){
    const auto model=tab==1?Head(proc.currentHead()):Head::Rift;
    const int c=proc.skin.load()+int(model)*Theme::count;
    if(terrainColour!=c||!terrain.isValid()){
        terrainColour=c;
        terrain=Image(Image::ARGB,700,287,true,SoftwareImageType{});
        Graphics ink(terrain);
        for(int i=0;i<34;i++){
            Path p;
            float z=i/33.f;
            for(int j=0;j<=232;j++){
                float x=j/232.f;
                auto ridge=[&](float pos,float w){
                    float t=(x-pos)/w;
                    return std::exp(-t*t);
                };
                float h=139*ridge(.53f+.13f*z,.088f+.12f*z)+59*ridge(.34f-.14f*z,.119f)+92*ridge(.778f+.14f*z,.109f);
                // Echo the physical head's silhouette on the wireframe.
                if(model==Head::Crown){
                    h=0;
                    for(int t=-2;t<=2;t++)
                        h+=(156-22*std::abs(t))*ridge(.52f+.116f*t+.05f*z,.038f+.06f*z);
                }else if(model==Head::Caldera){
                    h=137*ridge(.53f,.245f+.12f*z)-80*ridge(.53f,.07f+.05f*z)+37*ridge(.7f,.058f);
                }else if(model==Head::Forge){
                    h=0;
                    for(float t:{.24f,.38f,.64f,.78f}){
                        float w=(x-t-.045f*z)/(.055f+.055f*z);
                        h+=119/(1+w*w*w*w*w*w);
                    }
                }else if(model==Head::Razor||model==Head::Strike){
                    h=0;
                    for(int t=-2;t<=2;t++){
                        const auto u=x-.5f-.125f*t-.09f*z;
                        h=jmax(h,166.f-30*std::abs(t)-std::abs(u)*(u<0?1410:4900));
                    }
                }else if(model==Head::Summit){
                    h=0;
                    for(int t=-1;t<=1;t++)
                        h=jmax(h,165.f-48*std::abs(t)-std::abs(x-.52f-.06f*z-.186f*t)*(642-199*z));
                }
                h*=.86f+.12f*std::sin(x*42+z*8)+.059f*std::cos(x*79-z*6)+.051f*std::sin(x*132+z*11);
                float y=174+104*z-h*(1-.5f*z)+6*std::cos(x*21+z*11);
                if(!j)p.startNewSubPath(0,y);else p.lineTo(x*700,y);
            }
            Path under=p;
            under.lineTo(700,300);under.lineTo(0,300);under.closeSubPath();
            ink.setColour(Colour(0xff101418));ink.fillPath(under);
            ColourGradient wire(accent.withAlpha(0.f),0,0,accent.withAlpha(0.f),700,0,false);
            wire.addColour(.53,accent.withAlpha(.95f-.59f*z));wire.addColour(.80,accent.withAlpha(.75f-.69f*z));
            ink.setGradientFill(wire);ink.strokePath(p,PathStrokeType(1.7f));
        }
    }
    g.drawImageAt(terrain,834,112);
}
inline void Console::vectorPanel(Graphics& g,const float* db){
    const Colour base(0xff101418),cut(0xff060709),divider(0xff31363b);
    rect(g,{0,0,1536,1024},base);
    rect(g,{0,0,1536,98},cut);
    mark(g,42,28,accent);text(g,{111,11,136,75},"RIFT",56,white,true,-.04f);
    presetStrip(g);
    for(int i=0;i<2;i++){
        float y=29+i*30;
        text(g,Box(1151,y-9,28,29),i?"R":"L",18,grey);
        for(int j=0;j<24;++j){
            bool on=db[i]>-58+2.55f*j;
            rect(g,{1185+j*9.7f,y,7,13},on?(j>21?Colour(0xfffa6052):accent):divider,1);
        }
    }
    g.setColour(lit(power)?accent:grey);
    Path ring;ring.addCentredArc(1484,48,21,21,0,.62f,5.663f,true);
    g.strokePath(ring,PathStrokeType(4.f));g.drawLine(1484,17,1484,50,5);
    if(g.getClipBounds().getBottom()<=98)return;
    rect(g,{0,98,246,755},cut);
    for(int i=0;i<5;i++){
        Box b=tabArea(i);
        bool active=i==tab;
        auto fg=active?black:white;
        if(active)rect(g,b,accent,10);
        float x=b.getX()+25,y=b.getY()+37;
        text(g,{b.getRight()-66,b.getY()+20,51,33},String("0")+String(i+1),22,active?black:grey,false,.08f);
        text(g,Box(x,b.getY()+57,173,51),sections[i],35,fg,true,-.015f,Justification::centredLeft);
        g.setColour(fg);
        if(i==0){
            for(int j=0;j<2;j++){g.drawRoundedRectangle(x+25*j,y-15,18,31,2,2);
                dot(g,x+25*j+9,y+7,3,fg);}
        }else if(i==1){
            g.drawRoundedRectangle(x,y-15,48,31,4,2.4f);
            for(int j=0;j<4;++j)dot(g,x+8+10*j,y+6,3,fg);
            line(g,x+1,y-4,x+47,y-4,fg,2);
        }else if(i==2){
            g.drawRect(x,y-17,35.f,35.f,2.f);
            for(int j=0;j<4;++j)g.drawEllipse(x+5+j%2*14,y-12+j/2*14,10,10,2);
        }else if(i==3){
            for(int j=0;j<4;++j){
                line(g,x+13*j,y-17,x+13*j,y+17,fg,2);
                rect(g,Box(x-5+13*j,y+((j*7)%21)-10,10,6),fg,1);
            }
        }else{
            Path wave;
            wave.startNewSubPath(x,y);
            for(int j=0;j<=46;j++)wave.lineTo(x+j,y-14*std::sin(j*.17f));
            g.strokePath(wave,PathStrokeType(3));
        }
    }
    for(int i=0;i<17;i++)line(g,873+i*38,132,873+i*38,394,Colour(0xff20262b));
    for(int i=0;i<7;i++)line(g,873,136+i*38,1481,136+i*38,Colour(0xff20262b));
    mountain(g);
    text(g,{283,137,518,39},String("VECTOR    /    ")+String(descriptions[tab]).toUpperCase(),22,accent,true,.14f,Justification::centredLeft);
    String title=tab==1?channels[int(proc.read(channel))]:tab==2?cabs[int(proc.read(cabType))]:
        tab==0?"Stompbox":tab==3?"9 bands":"Time & space";
    if(tab==1&&art.custom())art.logo(g,{278,180,505,118},white,accent,true);
    else text(g,{275,167,574,131},title,112,white,true,-.042f,Justification::centredLeft);
    if(tab==1&&singleChannel(proc.currentHead())){
        text(g,Box(285,312,554,65),"HIGH GAIN",24,grey,true,.06f,Justification::centredLeft);
    }else if(tab==1||tab==2)for(int j=0;j<3;j++){
        Box b=optionArea(j);
        bool active=j==int(proc.read(tab==1?channel:cabType));
        rect(g,b,active?accent:Colour(0xff252a30),6);
        text(g,b,String(tab==1?channels[j]:selection[j]).toUpperCase(),23,active?black:white);
    }else{
        const char* detail=tab==0?"OCTAVE   /   FUZZ   /   OD   /   PHASER":tab==3?"65 Hz     —     12 kHz":"CHORUS   /   DELAY   /   REVERB";
        text(g,Box(285,312,554,65),String::fromUTF8(detail),24,grey,true,.06f,Justification::centredLeft);
    }
    line(g,247,406,1536,406,divider,2);
    rect(g,{0,852,1536,172},Colour(0xff181c21));
    line(g,0,852,1536,852,divider,2);
}
inline void Console::drawStrip(Graphics& g,const Slot& d){
    const auto b=d.box;
    const auto k=norm(d.id);
    float x=b.getCentreX();
    bool focus=d.id==hot;
    if(d.id<=output){
        auto left=b.getX()+17;
        text(g,{left,875,302,40},String(d.title).toUpperCase(),21,focus?accent:grey,true,.13f,Justification::centredLeft);
        text(g,{left,907,307,61},reading(d.id),44,white,true,-.015f,Justification::centredLeft);
        rect(g,{left,979,290,5},Colour(0xff42454b),2);
        rect(g,{left,979,290*k,5},accent,2);
        rect(g,{left+290*k-3,973,6,16},white,2);
        return;
    }
    const float top=faderTop,end=top+faderHeight,thumb=end-k*faderHeight;
    if(focus)rect(g,b.reduced(3),accent.withAlpha(.07f),7);
    text(g,b.withHeight(40),String(d.title).toUpperCase(),b.getWidth()<145?19.f:23.f,focus?accent:white,true,.04f);
    const auto unlit=Colour(0xff363d43);
    for(int j=0;j<=20;++j){
        float y=top+j*faderHeight/20;
        line(g,x-36,y,x-(j%5?42:49),y,unlit,2);
        line(g,x+36,y,x+(j%5?42:49),y,unlit,2);
    }
    for(int j=0;j<32;++j){
        float y=end-(j+.5f)*faderHeight/32;
        rect(g,centre(x,y,46,5.3f),y<thumb?unlit:accent.withAlpha(.55f+.45f*j/31.f),1);
    }
    rect(g,centre(x,thumb,79,22),Colour(0xff080a0b),4);
    rect(g,centre(x,thumb,72,13),focus?accent:white,3);
    text(g,centre(x,803,b.getWidth()-2,45),reading(d.id),b.getWidth()<146?24.f:30.f,accent,true,-.005f);
}
}
