#pragma once
namespace rift {
// All artwork is generated locally. A panel holds just its current insert and
// one knob. Only the pointer moves, keeping the light source fixed in space.
class HeadArt {
    using Box=Rectangle<float>;
    static constexpr int width=1392,height=484;
    Head head=Head::Rift;
    int skin=-1;
    Image insert,cap;
    const Theme& palette()const{return Theme::get(skin);}
    Colour tint(uint32 argb)const{return palette().tint(argb);}
    static float clamp(float x){return jlimit(0.f,1.f,x);}
    static float square(float x){return x*x;}
    static float noise(int x,int y){
        uint32 h=uint32(x)*0x9e3779b9u+uint32(y)*0x85ebca6bu;
        h^=h>>16;h*=0x7feb352du;h^=h>>15;
        return float(h&65535)/65535.f-.5f;
    }
    static Colour shade(Colour c,float k){
        auto channel=[&](int n){return uint8(jlimit(0,255,int(n*k)));};
        return Colour(channel(c.getRed()),channel(c.getGreen()),channel(c.getBlue()));
    }
    static void polygon(Path& p,std::initializer_list<Point<float>> points){
        p.startNewSubPath(*points.begin());
        for(auto i=points.begin()+1;i!=points.end();++i)p.lineTo(*i);
        p.closeSubPath();
    }
    static Path octagon(Box r,float d){
        Path p;float x=r.getX(),y=r.getY(),w=r.getRight(),h=r.getBottom();
        polygon(p,{{x+d,y},{w-d,y},{w,y+d},{w,h-d},{w-d,h},{x+d,h},{x,h-d},{x,y+d}});
        return p;
    }
    static Path word(String s,Box target,bool serif,float spacing,float slant=0){
        auto type=serif?Font::getDefaultSerifFontName():Font::getDefaultSansSerifFontName();
        Font f(FontOptions(type,104.f,Font::bold).withKerningFactor(spacing));
        GlyphArrangement letters;letters.addLineOfText(f,s,0,0);
        Path p;letters.createPath(p);
        p.applyTransform(AffineTransform::shear(slant,0));
        p.scaleToFit(target.getX(),target.getY(),target.getWidth(),target.getHeight(),false);
        return p;
    }
    void raised(Graphics& g,const Path& p,Colour bright,Colour low,bool flat)const{
        if(flat){g.setColour(bright);g.fillPath(p);return;}
        auto b=p.getBounds();
        g.setColour(Colours::black.withAlpha(.66f));
        for(int i=1;i<=5;i++)g.fillPath(p,AffineTransform::translation(i*.65f,i*1.7f));
        g.setColour(low.darker(.6f));
        for(int i=4;i>=1;i--)g.fillPath(p,AffineTransform::translation(0,i));
        ColourGradient shine(bright,0,b.getY(),low,0,b.getBottom(),false);
        shine.addColour(.28,bright.brighter(.34f));shine.addColour(.55,low);
        shine.addColour(.62,low.interpolatedWith(bright,.43f));shine.addColour(.94,bright);
        g.setGradientFill(shine);g.fillPath(p);
        g.setColour(bright);g.strokePath(p,PathStrokeType(1.f));
    }
    void bolt(Graphics& g,float x,float y,float a){
        auto disk=[&](float r){g.fillEllipse(x-r,y-r,2*r,2*r);};
        g.setColour(Colour(0x55ffffff));g.fillEllipse(x-11,y-9,22,22);
        g.setColour(Colour(0xff080808));disk(11);
        g.setGradientFill(ColourGradient(Colour(0xfff0eee4),x-3,y-6,Colour(0xff171619),x+3,y+5,false));disk(8);
        g.setColour(Colour(0xff0a0909));
        for(int i=0;i<2;++i){
            float dx=std::cos(a)*6,dy=std::sin(a)*6;
            g.drawLine(x-dx,y-dy,x+dx,y+dy,2.4f);
            a+=pi*.5f;
        }
    }
    // A woven grille, machined tread, perforated screen or bookmatched timber.
    Colour grille(int i,int j,float grain)const{
        const float u=float(i-width/2),v=float(j-132);
        if(head==Head::Crown){
            const int a=i%8,b=j%8;
            float weave=.43f+.37f*std::cos(.78f*a+.25f*std::sin(.78f*b))+.1f*(b<4);
            if(((i/8+j/8)&1)==0)weave=.51f+.38f*std::cos(.78f*b)+.1f*(a<4);
            return shade(tint(0xff463d36),weave+.17f*grain);
        }
        if(head==Head::Caldera){
            // Alternating embossed steel lozenges.
            float a=float((i+j)%44)-22,b=float((i-j+264)%44)-22;
            if(((i+j)/44+(i-j+264)/44)%2)std::swap(a,b);
            float e=std::abs(a)*.23f+square(b*.057f);
            float k=.74f+.22f*std::cos(.01f*i)+.16f*grain;
            if(e<1)k+=.52f-.8f*a*.24f-.31f*b*.06f;
            else if(e<1.38f)k*=.42f;
            return shade(tint(0xff4c4e52),k);
        }
        if(head==Head::Forge){
            const float dx=std::abs(std::abs(u)-476)-91;
            const float glow=1.f/(1+square(dx/54)+square((v-20)/78));
            const float body=clamp(1.1f-square(dx/64)-square((v-18)/122));
            float heat=glow*.4f+body*(.41f+.11f*std::sin(v*.54f));
            if(std::abs(dx)<31&&v>-42&&v<85)
                heat+=.31f+.7f*std::cos(dx*.55f)+.19f*std::sin(.34f*v);
            if(std::abs(dx)<47&&std::abs(v+67+std::sqrt(jmax(0.f,47*47.f-dx*dx))*.4f)<6)heat+=.58f;
            if(std::abs(dx+17)<9&&std::abs(v+63)<8)heat+=1.02f;
            if(std::abs(std::abs(dx)-48)<3&&v>-68&&v<92)heat+=.39f;
            if(std::abs(dx)<49&&(std::abs(v+46)<5||std::abs(v-85)<6))heat*=.22f;
            const float x=float((i+(j/10%2)*6)%12)-6,y=float(j%10)-5;
            if(square(x)+square(y)<22){
                if(heat>1)return tint(0xfffd5c12).interpolatedWith(tint(0xffffeb98),clamp(heat-1));
                return shade(tint(0xffec430c),heat);
            }
            return shade(tint(0xff34373a),.65f+.2f*grain+.43f*y/5.f+glow*.28f);
        }
        if((head==Head::Razor||head==Head::Strike)){
            // Mirrored banks of bevelled slits with a backlit steel mesh.
            const float dx=std::abs(u)+.45f*v;
            const float slit=std::fmod(dx+80.f,40.f);
            const float glow=clamp(1-square((std::abs(u)-466)/230)-square(v/124));
            if(slit<15){
                if(slit<3)return tint(0xff08090b);
                const auto mesh=((i+j)%5==0||(i-j)%5==0)?.38f:1.f;
                return shade(tint(0xffff4815),(.09f+1.6f*glow)*mesh);
            }
            return shade(tint(0xff45474d),.64f+.12f*grain+.36f*v/132.f+
                         (slit<18?1.13f:slit>37?-.36f:0.f));
        }
        if(std::abs(u)>343){
            // The cut bends around a knot. Different widths and streaks run
            // along the grain in each half of this bookmatched pair.
            const float d=std::abs(u);
            const float bend=24.f*std::sin(.011f*d+.009f*v)+11.f*std::sin(.022f*d-.007f*v);
            const float w=d+bend+46.f/(1+square((d-493)/54)+square((v+45)/73));
            auto streak=[&](float f){
                int n=int(f);float t=f-n;
                return noise(n,45)*(1-t)+noise(n+1,45)*t;
            };
            float wood=.35f*streak(w*.062f)+.29f*streak(w*.27f)+.2f*streak(w);
            float ripple=.06f*std::cos(.14f*w+.032f*v)+.03f*std::cos(w*2.85f+.14f*v);
            return shade(tint(0xff995339),.82f+wood+ripple+.15f*grain);
        }
        float warp=.22f*std::cos(i*.9f)+.16f*std::cos(j*1.28f);
        return shade(tint(0xffc7ad86),.75f+warp+.17f*grain-.27f*float(((i/7+j/5)%2)==0));
    }
    void material(){
        insert=Image(Image::RGB,width,height,false,SoftwareImageType{});
        Image::BitmapData pixels(insert,Image::BitmapData::writeOnly);
        const auto plate=tint(head==Head::Crown?0xffdbb56e:head==Head::Caldera?0xff353639:
                              head==Head::Forge?0xff202123:(head==Head::Razor||head==Head::Strike)?0xff22252a:0xff312823);
        for(int j=0;j<height;j++){
            float v=std::min(j,262-j);
            float brush=noise(34,j)*.09f;
            for(int i=0;i<width;i++){
                const float grain=noise(i,j),u=std::min(i,width-1-i);
                const float light=.92f+.08f*std::sin(.005f*i)+.06f*std::sin(.013f*i);
                Colour c;
                if(j<262){
                    float ao=.28f+.72f*clamp(std::min(u,v)/24.f);
                    c=shade(grille(i,j,grain),light*ao);
                }else{
                    float ao=.44f+.56f*clamp(std::min(u,float(std::min(j-262,height-j)))/10.f);
                    float k=light+.14f*std::cos((j-262)*.018f)+brush+.095f*grain;
                    c=shade(plate,k*ao);
                }
                pixels.setPixelColour(i,j,c);
            }
        }
    }
public:
    void select(Head model,int colour){
        if(head==model&&skin==colour)return;
        head=model;skin=colour;insert={};cap={};
    }
    bool custom()const{return head!=Head::Rift;}
    // The same relief dies are printed flat on the console variants.
    void logo(Graphics& g,Box box,Colour fg,Colour detail,bool flat)const{
        if(!g.clipRegionIntersects(box.expanded(5).getSmallestIntegerContainer()))return;
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::scale(box.getWidth()/660.f,box.getHeight()/200.f)
                       .translated(box.getCentreX(),box.getCentreY()));
        Path p;
        const auto metal=head==Head::Crown?tint(0xff956b34):tint(0xff777675);
        if(head==Head::Crown){
            polygon(p,{{-71,-84},{-38,-63},{-27,-85},{-13,-67},{0,-98},{13,-67},{27,-85},{38,-63},{71,-84},{47,-43},{-47,-43}});
            for(float side:{-1.f,1.f})for(int i=0;i<3;i++){
                float y=-48.f-10*i;
                polygon(p,{{side*75,y},{side*(260-44*i),y-6},{side*75,y-5}});
            }
            p.addPath(word("CROWN",{-261,-23,522,76},true,.09f));
            p.addPath(word("80",{-38,62,76,34},true,.05f));
            for(float side:{-1.f,1.f})polygon(p,{{side*58,72},{side*243,76},{side*58,80}});
        }else if(head==Head::Caldera){
            p=word("CALDERA",{-313,-22,626,82},false,.033f,-.21f);
            Path peak;
            polygon(peak,{{-207,-41},{-70,-46},{-12,-95},{30,-95},{-17,-41}});
            polygon(peak,{{-2,-41},{35,-82},{72,-46},{207,-41}});
            polygon(peak,{{-310,78},{300,78},{125,86},{-283,86}});
            raised(g,peak,detail,detail.darker(.5f),flat);
        }else if(head==Head::Forge){
            p=word("FORGE",{-323,-58,424,116},false,-.015f,-.2f);
            Path number=word("51",{150,-58,164,116},false,-.035f,-.2f);
            polygon(number,{{104,56},{125,-56},{135,-56},{114,56}});
            raised(g,number,detail,detail.darker(.58f),flat);
        }else if((head==Head::Razor||head==Head::Strike)){
            p=word(head==Head::Strike?"STRIKE":"RAZOR",{-279,-55,558,110},false,.016f,-.27f);
            Path blade;
            polygon(blade,{{-302,69},{239,69},{-267,85}});
            polygon(blade,{{302,-69},{-239,-69},{267,-85}});
            raised(g,blade,detail,detail.darker(.43f),flat);
        }else{
            p=word("SUMMIT C",{-273,15,546,62},false,.13f);
            Path peaks;
            polygon(peaks,{{-210,-7},{-124,-12},{-63,-64},{-39,-47},{0,-95},{42,-42},{64,-64},{125,-12},{210,-7},
                           {112,-7},{66,-39},{50,-30},{69,-7},{0,-68},{-63,-7},{-48,-36},{-63,-40},{-113,-7}});
            polygon(peaks,{{-34,-7},{0,-45},{35,-7},{0,-24}});
            raised(g,peaks,detail,detail.darker(.55f),flat);
        }
        raised(g,p,fg,metal,flat);
    }
    void plate(Graphics& dest,const float* centres){
        if(!insert.isValid()){
            material();
            Graphics g(insert);
            g.addTransform(AffineTransform::translation(-72,-268));
            auto accent=palette().accent;
            auto edge=tint(0xffa99f8d);
            bool crown=head==Head::Crown,summit=head==Head::Summit,forge=head==Head::Forge;
            if(crown){
                for(int offset:{0,6}){
                    g.setColour(tint(offset?0xffaa8350:0xffffe2a0));
                    g.drawRoundedRectangle(87.f+offset,281.f+offset,1362.f-2*offset,236.f-2*offset,12,offset?2:4);
                }
            }else if(summit){
                for(float x:{424.f,1112.f}){
                    g.setColour(Colours::black);g.fillRect(x-9,270.f,18.f,259.f);
                    g.setColour(edge);g.fillRect(x-6,270.f,5.f,259.f);
                    g.setColour(tint(0xff70503b));g.fillRect(x,270.f,4.f,259.f);
                }
            }else if(forge){
                for(float x:{106.f,441.f,1095.f,1430.f}){
                    g.setGradientFill(ColourGradient(tint(0xff57585c),x-14,0,tint(0xff131316),x+11,0,false));
                    g.fillRect(x-13,269.f,26.f,261.f);
                    for(float y:{298.f,501.f})bolt(g,x,y,x*y);
                }
            }
            if((head==Head::Razor||head==Head::Strike)){
                Path shield;
                polygon(shield,{{359,272},{1177,272},{1060,529},{476,529}});
                g.setColour(tint(0xff090a0d));g.fillPath(shield);
                g.setColour(tint(0xff777b7e));g.strokePath(shield,PathStrokeType(4.f));
                for(float x:{409.f,1127.f})bolt(g,x,303,x);
                for(float x:{494.f,1042.f})bolt(g,x,505,x);
            }else if(!crown){
                const Box b=summit?Box(502,314,532,172):forge?Box(469,312,598,176):Box(342,289,852,220);
                auto bevel=[&](Box bounds){return octagon(bounds,summit?5:forge?12:40);};
                g.setColour(Colour(0xbd000000));g.fillPath(bevel(b.expanded(6).translated(2,8)));
                g.setGradientFill(ColourGradient(edge,0,b.getY(),tint(0xff665f5a),0,b.getBottom(),false));
                g.fillPath(bevel(b.expanded(4)));
                g.setGradientFill(ColourGradient(tint(forge?0xff3d3e40:summit?0xff2e2820:0xff361b19),0,b.getY(),tint(0xff080708),0,b.getBottom(),false));
                g.fillPath(bevel(b));
                g.setColour(forge?accent.withAlpha(.5f):edge.withAlpha(.7f));
                g.strokePath(bevel(b.reduced(8)),PathStrokeType(2.f));
                for(float x:{b.getX()+29,b.getRight()-29})bolt(g,x,399,x);
            }
            auto bounds=(head==Head::Razor||head==Head::Strike)?Box(473,315,590,158):crown?Box(421,294,694,202):forge?Box(512,308,512,182):summit?Box(543,334,450,122):Box(410,303,716,183);
            logo(g,bounds,tint(crown?0xffffe3a8:0xfff2ede1),(head==Head::Razor||head==Head::Strike)?accent:summit?tint(0xffffce7e):tint(0xffff7232),false);
            auto ink=tint(crown?0xff271d12:0xfff7eddc);
            for(float y:{538.f,743.f}){
                g.setColour(crown?ink:forge?accent:edge);
                g.drawLine(87,y,1449,y,forge?3:1.6f);
            }
            for(float x:{93.f,1443.f})for(float y:{556.f,725.f})bolt(g,x,y,x+y);
            for(int i=0;i<7;i++){
                float x=centres[i],y=628;
                for(int k=0;k<8;k++){
                    g.setColour(Colour(0x19000000));g.fillEllipse(x-53-k,y-46-k,106.f+2*k,106.f+2*k);
                }
                for(int k=0;k<=20;k++){
                    float a=(k-10)*.235f,dx=std::sin(a),dy=-std::cos(a);
                    g.setColour(!crown&&k==10?accent:ink);
                    float r=k%2?66.f:72.f;
                    if(crown||summit){
                        if(k%2==0){
                            g.setFont(FontOptions(17.f,Font::bold));
                            g.drawText(String(k/2),Box(x+dx*74-14,y+dy*74-10,28,20),Justification::centred);
                        }else g.fillEllipse(x+dx*67-1.6f,y+dy*67-1.6f,3.2f,3.2f);
                    }else g.drawLine(x+dx*61,y+dy*61,x+dx*r,y+dy*r,k%2?1.4f:forge?4.f:2.8f);
                }
                g.setColour(ink);g.setFont(FontOptions(27.f,Font::bold).withKerningFactor(.06f));
                g.drawText(String(spec[gain+i].name).toUpperCase(),Box(x-89,700,178,36),Justification::centred);
            }
        }
        Graphics::ScopedSaveState save(dest);
        Path path;path.addRoundedRectangle(72,268,1392,484,20);
        dest.reduceClipRegion(path);dest.setOpacity(1.f);dest.drawImageAt(insert,72,268);
    }
    void knob(Graphics& g,float x,float y,float radius,float angle){
        const bool crown=head==Head::Crown,forge=head==Head::Forge,summit=head==Head::Summit;
        if(!cap.isValid()){
            cap=Image(Image::ARGB,116,116,true,SoftwareImageType{});
            Image::BitmapData pixels(cap,Image::BitmapData::writeOnly);
            const auto black=tint(0xff272628),bright=tint((head==Head::Razor||head==Head::Strike)?0xff484b51:crown?0xffe6c27b:summit?0xffffedc5:forge?0xff3e3d40:0xffd7d5cf);
            for(int j=0;j<116;j++)for(int i=0;i<116;i++){
                float u=i-57.5f,v=j-57.5f,r=std::sqrt(u*u+v*v);
                if(r>=56)continue;
                float a=std::atan2(u,-v),light=std::cos(a+.42f),grain=noise(i,j);
                float bevel=.78f+.36f*light;
                float sheen=std::cos(a*3+1.2f)+.6f*std::cos(5*a+.75f);
                float knurl=std::cos(a*(forge?34:66));
                Colour c=shade(black,.75f+light*.37f+knurl*.48f);
                float rim=crown?36:summit?48:forge?42:46;
                if(r<rim){
                    c=shade(bright,summit?.91f-v*.0035f:.87f+.23f*sheen+.046f*std::sin(r*2.35f)+.07f*grain);
                    if(r>rim-3)c=shade(bright,bevel+.2f*sheen);
                }else if(r<rim+2)c=Colours::black;
                else if(r<rim+4)c=shade(summit?bright:black,1+light*.6f);
                if(r>53)c=shade(black,bevel*.66f);
                pixels.setPixelColour(i,j,c.withAlpha(clamp(56-r)));
            }
        }
        const float k=radius/55;
        Graphics::ScopedSaveState save(g);
        g.setOpacity(1.f);g.drawImage(cap,Box(x-58*k,y-58*k,116*k,116*k));
        g.addTransform(AffineTransform::scale(k).rotated(angle).translated(x,y));
        if(summit){
            Path fin;polygon(fin,{{-6,-54},{6,-54},{18,23},{9,36},{-9,36},{-18,23}});
            g.setColour(Colour(0x92000000));g.fillPath(fin,AffineTransform::translation(2,4));
            g.setGradientFill(ColourGradient(tint(0xffc7aa77),-16,0,tint(0xfffff8dd),7,0,false));g.fillPath(fin);
            g.setColour(tint(0xff4b321f));g.fillRoundedRectangle(-2,-51,4,36,1);
        }else if((head==Head::Razor||head==Head::Strike)){
            g.setColour(palette().accent);
            Path blade;polygon(blade,{{-5,-53},{5,-53},{2,-6},{-2,-6}});g.fillPath(blade);
        }else if(crown){
            g.setColour(tint(0xfffff6dc));g.fillRoundedRectangle(-3,-54,6,16,1);
            g.setColour(tint(0xff171411));g.fillRect(-2,-35,4,19);
        }else if(forge){
            g.setColour(tint(0xfffdf7df));g.fillRoundedRectangle(-4,-53,8,35,2);
            g.setColour(palette().accent);g.fillEllipse(-5,-10,10,10);
        }else{
            g.setColour(tint(0xff211716));g.fillRoundedRectangle(-4,-49,8,39,2);
            g.setColour(palette().accent);g.fillRect(-2,-47,4,33);
        }
    }
};
}
