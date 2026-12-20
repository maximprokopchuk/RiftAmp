#pragma once
namespace rift {
inline void Console::key(Graphics& g,Box b,const String& caption,bool pressed){
    rect(g,b,Colour(0xff3f3930),6);
    auto top=b.reduced(3).withTrimmedBottom(pressed?2.f:7.f);
    gradient(g,top,pressed?print.brighter(.22f):Colour(0xfffffef4),pressed?print:Colour(0xffc7c2b5),4);
    line(g,top.getX()+3,top.getY()+2,top.getRight()-3,top.getY()+2,white.withAlpha(.65f),2);
    text(g,top,caption,24,pressed?Colours::white:black,true,.08f);
    if(pressed)rect(g,centre(top.getCentreX(),top.getBottom()-7,34,3),white,1);
}
inline void Console::studioMeter(Graphics& g,int ch,float db){
    const auto b=meterArea(ch);
    float x=b.getCentreX(),y=b.getBottom()+20;
    gradient(g,b.expanded(2),Colour(0xff6e6557),Colour(0xfffaf9ec),14);
    gradient(g,b,Colour(0xff161616),Colour(0xff45433f),14);
    rect(g,b.reduced(8),Colour(0xff090806),9);
    Graphics::ScopedSaveState save(g);
    auto glass=b.reduced(15);
    g.reduceClipRegion(glass.toNearestInt());
    ColourGradient glow(Colour(0xfffff8dd),x,y-120,Colour(0xffb89052),x+240,y-128,true);
    glow.addColour(.67,Colour(0xffffe7ad));g.setGradientFill(glow);g.fillRect(glass);
    const Colour red(0xffb32a1a);
    auto point=[&](float a,float r){return Point<float>(x+std::sin(a)*r,y-std::cos(a)*r);};
    constexpr int ticks[]={-48,-36,-30,-24,-18,-12,-9,-6,-3,-1,0};
    for(int k=0;k<51;++k){
        float a=-.91f+k*.0364f;
        bool major=k%5==0;
        auto t=point(a,166),u=point(a,major?187.f:176.f);
        line(g,t.x,t.y,u.x,u.y,k>=40?red:black,major?3.f:1.75f);
        if(k<50){
            auto v=point(a+.038f,166);
            line(g,t.x,t.y,v.x,v.y,k>=40?red:black,k>=40?7.f:2.f);
        }
        if(major){
            auto l=point(a,202);
            text(g,centre(l.x,l.y,37,25),String(ticks[k/5]),18,k>=40?red:black);
        }
    }
    text(g,centre(x,y-108,105,43),"dBFS",30,black,true,.08f);
    text(g,centre(x,y-71,98,24),ch?"RIGHT":"LEFT",16,black,true,.14f);
    float a=-.97f;
    if(db>=0)a=.91f;
    else for(int i=0;i<10;i++)if(db>=ticks[i]&&db<ticks[i+1]){
        a=-.91f+.182f*(i+(db-ticks[i])/(ticks[i+1]-ticks[i]));
        break;
    }
    auto tip=point(a,194);
    line(g,x+5,y,tip.x+5,tip.y+3,black.withAlpha(.25f),4);
    line(g,x,y,tip.x,tip.y,black,3);
    dot(g,x,y,50,black);
    gradient(g,glass.withHeight(24),Colour(0x71442d16),Colour(0x00442d16),0);
    gradient(g,glass.withHeight(60),Colour(0x32ffffff),Colour(0x00ffffff),0);
}
inline void Console::studioPanel(Graphics& g,const float* db){
    gradient(g,{0,0,1536,1024},Colour(0xff603820),Colour(0xff442219),0);
    for(float side:{0.f,1498.f}){
        for(int i=1;i<37;i++){
            const float x=side+i;
            g.setColour((i%3?Colour(0xff261307):Colour(0xffe39955)).withAlpha(.13f+.1f*std::sin(i*1.6f)));
            Path grain;grain.startNewSubPath(x,0);grain.cubicTo(x+7,200,x-5,620,x,1024);
            g.strokePath(grain,PathStrokeType(1.7f));
        }
        line(g,side+3,0,side+3,1024,Colour(0xffbd8155),2);
        line(g,side+35,0,side+35,1024,Colour(0xff2a190d),4);
    }
    gradient(g,{38,0,1460,1024},Colour(0xfff8f5e9),Colour(0xffb4aea2),3);
    gradient(g,{40,109,1456,737},Colour(0xffe6e3d6),Colour(0xfff4f1e4),4);
    for(int y=1;y<846;y+=3){
        line(g,41,y,1494,y,Colour(0x0d745a36),.65f);
        line(g,41,y+1,1494,y+1,Colour(0x45ffffff),.6f);
    }
    for(int y:{105,403,509,846}){
        line(g,39,y,1497,y,Colour(0xff989388),2);
        line(g,39,y+2,1497,y+2,Colour(0xffffffff),2);
    }
    auto bolt=[&](float x,float y){
        dot(g,x,y+1,9,white);dot(g,x,y,9,Colour(0xff817e74));dot(g,x,y,7,Colour(0xffccc8bd));
        line(g,x-4,y+4,x+4,y-4,black,2);
    };
    for(float x:{58.f,1478.f})for(float y:{26.f,823.f})if(y>40||x<100)bolt(x,y);
    mark(g,88,26,print);
    text(g,{151,7,139,79},"RIFT",58,black,true,-.04f);
    rect(g,{321,14,147,65},black,6);rect(g,{1068,14,79,65},black,6);
    presetStrip(g);
    text(g,{1162,15,160,63},"STUDIO",29,print,true,.13f);
    text(g,{1328,20,91,55},"POWER",18,black);
    dot(g,1451,48,29,Colour(0xff786e62));dot(g,1451,48,25,black);
    dot(g,1451,48,18,lit(power)?print:Colour(0xff615b4d));
    if(lit(power)){dot(g,1451,48,12,accent);dot(g,1447,43,5,paper);}
    studioMeter(g,0,db[0]);studioMeter(g,1,db[1]);
    if(tab==1&&art.custom())art.logo(g,{1047,118,316,78},black,print,true);
    else text(g,Box(969,136,470,55),tab==1?"CHANNEL":tab==2?String(cabs[int(proc.read(cabType))]).toUpperCase():String(descriptions[tab]).toUpperCase(),29,black,true,.14f);
    if(tab==1&&singleChannel(proc.currentHead())){
        text(g,Box(971,191,468,94),"HIGH GAIN",40,print,true,.08f);
    }else if(tab==1||tab==2){
        for(int i=0;i<3;i++)
            key(g,optionArea(i),String(tab==1?channels[i]:selection[i]).toUpperCase(),i==int(proc.read(tab==1?channel:cabType)));
    }else{
        const String caption=tab==0?uiText("PEDALS","ПЕДАЛИ"):tab==4?uiText("TIME FX","ЭФФЕКТЫ"):String("9 BAND");
        text(g,Box(971,191,468,94),caption,56,print,true,.035f);
        if(tab!=3)for(int j=0;j<7;j++){
            const float xx=1070.f+45*j;
            rect(g,{xx,306,16,45},Colour(0xff544f48),7);
            rect(g,{xx+2,307,12,40},black,6);
        }
    }
    for(int i=0;i<5;i++)key(g,tabArea(i),String(sections[i]).toUpperCase(),tab==i);
    gradient(g,{38,849,1460,175},Colour(0xff353534),Colour(0xff19191a),2);
    for(int i=1;i<4;i++)line(g,67+i*350,882,67+i*350,990,Colour(0xff79776e),1);
    if(tab==0||tab==4)
        for(size_t i=1;i<switches.size();i++){
            float x=switches[i].box.getX()-8;
            line(g,x,532,x,816,Colour(0xffc0b9ab),2);
        }
}
inline void Console::drawKnob(Graphics& g,const Slot& d){
    const auto b=d.box;
    const bool footer=d.id<=output;
    float x=footer?b.getX()+70:b.getCentreX();
    float y=footer?935.f:b.getCentreY()+(tab==0||tab==4?1:6);
    float r=footer?44.f:jmin(64.f,b.getWidth()*.30f,b.getHeight()*.222f);
    if(d.id==gain||d.id==master)r+=6;
    const float k=norm(d.id),a=(k-.5f)*4.8f;
    const auto letters=footer?paper:black;
    const bool focus=d.id==hot;
    if(footer){
        text(g,{b.getX()+140,890,188,38},String(d.title).toUpperCase(),23,paper,true,.08f);
        text(g,{b.getX()+132,932,204,49},reading(d.id),33,accent,true,0);
    }else{
        text(g,b.withHeight(41),String(d.title).toUpperCase(),b.getWidth()<139?20.f:24.f,focus?print:black,true,.045f);
        text(g,b.withTrimmedTop(b.getHeight()-48),reading(d.id),26,print,true,.03f);
    }
    for(int i=0;i<=20;i++){
        float rad=-2.4f+i*.24f,dx=std::sin(rad),dy=-std::cos(rad);
        float start=r+7,end=r+(i%2?11.f:17.f);
        line(g,x+start*dx,y+start*dy,x+end*dx,y+end*dy,letters,i%2?1.2f:2.5f);
        if(!footer&&tab==1&&i%10==0){
            float n=r+28;
            text(g,centre(x+n*dx,y+n*dy,25,21),String(i/2),17,letters);
        }
    }
    for(int i=0;i<8;i++)dot(g,x+1,y+7,r+i,Colour(0x11110c05));
    if(!footer&&tab==1&&art.custom()){art.knob(g,x,y,r,a);return;}
    dot(g,x,y,r+2,focus?accent:Colour(0xff110f0d));
    g.setGradientFill(ColourGradient(Colour(0xff585958),x,y-r,Colour(0xff101010),x,y+r,false));
    g.fillEllipse(centre(x,y,r*2,r*2));
    for(int j=0;j<48;j++){
        float theta=j*6.2831853f/48+a;
        line(g,x+std::sin(theta)*r*.77f,y-std::cos(theta)*r*.77f,
             x+std::sin(theta)*r,y-std::cos(theta)*r,Colour(0xb0080705),2.7f);
    }
    dot(g,x,y,r*.84f,Colour(0xff151513));
    dot(g,x,y,r*.75f,Colour(0xff2c2e2f));
    ColourGradient metal(Colour(0xff74716a),x-r*.45f,y-r*.56f,Colour(0xffa4a298),x+r*.45f,y+r*.56f,false);
    metal.addColour(.21,Colour(0xfffbf8eb));metal.addColour(.44,Colour(0xffc6c3b9));
    metal.addColour(.73,Colour(0xffe6e2d6));metal.addColour(.97,Colour(0xff898880));
    g.setGradientFill(metal);g.fillEllipse(centre(x,y,r*1.35f,r*1.35f));
    for(float t=.16f;t<.62f;t+=.068f){
        g.setColour(Colour(0x209d9888));g.drawEllipse(centre(x,y,r*t*2,r*t*2),1);
    }
    line(g,x+std::sin(a)*r*.71f,y-std::cos(a)*r*.71f,x+std::sin(a)*r*.99f,y-std::cos(a)*r*.99f,
         focus?accent:Colours::white,6.f);
}
}
