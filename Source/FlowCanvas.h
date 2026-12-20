#pragma once
#include "Flow.h"
#include "GraphGear.h"
#include "ToneStatus.h"
#include "PedalGuide.h"
#include <functional>
#include <vector>

namespace rift {
// A sequence has one insertion point before each element and one at its
// end. A fork occupies one element in the enclosing sequence. Its children
// end at Divider and Mix, so even two empty branches have distinct gaps.
class FlowCanvas final : public juce::Component {
    using Box=graph::Box;
    using Point=graph::Point;
    using Colour=graph::Colour;
    using String=graph::String;
    using Graphics=graph::Graphics;
    static constexpr float step=150,space=42,port=52,arm=102,junction=72;
    std::array<String,Flow::maxBanks> models;
    juce::Image brand=toneLogo();
    bool online(const FlowNode& n)const{
        return n.kind==FlowNode::Native&&n.block==Route::Amplifier&&n.external&&models[n.slot].isNotEmpty();
    }
    String nodeName(const FlowNode& n)const{return online(n)?"TONE3000":title(n,flow);}
    struct Row {
        int end=0,items=0;
        float width=space,height=step;
    };
    struct Spot {
        Point p;
        int lane=0;
        bool audible=true;
    };
    struct Wire { Point from,to; int lane; bool audible; };
    Flow flow;
    graph::Palette colours;
    std::vector<Row> rows;
    std::vector<Spot> nodes,gaps,tags;
    std::vector<Wire> wires;
    std::vector<bool> allowed;
    int areaWidth=0,areaHeight=0,chosen=-1,over=-1,plus=-1,pressed=-1,pressedGap=-1;
    bool dragging=false,overview=false;
    int insertion=-1;
    float zoom=1;
    Point inputPort,outputPort,pointer;

    static bool fork(const FlowNode& n){return n.kind==FlowNode::Split||n.kind==FlowNode::Mix;}
    static float nodeWidth(const FlowNode& n){
        if(fork(n))return junction;
        if(n.kind==FlowNode::PedalFX)return 100;
        switch(n.block){
            case Route::Amplifier:case Route::Cabinet:return 108;
            case Route::Equalizer:return 94;
            default:return 82;
        }
    }
    // Compute subtree sizes from the leaves up. Row indices are token
    // offsets, never audio bank numbers or indices in a filtered view.
    int measure(int first){
        auto& row=rows[first];
        int i=first;
        while(i<flow.count){
            const auto& n=flow.nodes[i];
            if(n.kind==FlowNode::Divider||n.kind==FlowNode::Mix)break;
            if(n.kind==FlowNode::Split){
                const int mid=measure(i+1);
                if(mid>=flow.count||flow.nodes[mid].kind!=FlowNode::Divider)return flow.count+1;
                const int end=measure(mid+1);
                if(end>=flow.count||flow.nodes[end].kind!=FlowNode::Mix)return flow.count+1;
                const auto& a=rows[i+1];
                const auto& b=rows[mid+1];
                row.width+=2*arm+std::max(a.width,b.width);
                row.height=std::max(row.height,a.height+b.height);
                i=end+1;
            }else{
                row.width+=nodeWidth(n);
                ++i;
            }
            row.width+=space;
            ++row.items;
        }
        return row.end=i;
    }
    // Distribute spare space along the shorter branch. A parent never
    // draws a straight cable through a pair of parallel branches.
    void layoutRow(int first,float x,float y,float width,int lane,bool audible){
        const auto& row=rows[first];
        const float spacing=space+(width-row.width)/(row.items+1);
        Point last{x,y};
        int i=first;
        for(;;){
            gaps[i]={{x+spacing*.5f,y},lane,audible};
            x+=spacing;
            if(i==row.end){
                wires.push_back({last,{x,y},lane,audible});
                return;
            }
            const auto& n=flow.nodes[i];
            const Point at{x+nodeWidth(n)*.5f,y};
            wires.push_back({last,at,lane,audible});
            nodes[i]={at,lane,audible};
            if(n.kind!=FlowNode::Split){
                last=at;
                x+=nodeWidth(n);
                ++i;
                continue;
            }
            const auto& a=rows[i+1];
            const auto& b=rows[a.end+1];
            const float length=std::max(a.width,b.width);
            const float right=x+2*arm+length;
            const Point join{right-junction*.5f,y};
            nodes[b.end]={join,lane,audible};
            const auto& mix=flow.mixers[n.slot];
            for(int side=0;side<2;++side){
                const float cy=y+(side?a.height:-b.height)*.5f;
                const bool live=audible&&(mix.solo?mix.solo==side+1:side?mix.blend>0:mix.blend<100);
                const Point start{x+arm,cy},end{right-arm,cy};
                const float dy=side?11.f:-11.f;
                wires.push_back({at.translated(26,dy),start,side,live});
                wires.push_back({end,join.translated(-26,dy),side,live});
                tags.push_back({start.translated(-10,0),side,live});
                layoutRow(side?a.end+1:i+1,start.x,cy,length,side,live);
            }
            i=b.end+1;
            x=right;
            last=join;
        }
    }
    juce::Viewport* viewport()const{return findParentComponentOfClass<juce::Viewport>();}
    void arrange(){
        rows.assign(flow.count+1,Row{});
        nodes.assign(flow.count,Spot{});
        gaps.assign(flow.count+1,Spot{});
        tags.clear();wires.clear();
        if(measure(0)!=flow.count){nodes.clear();gaps.clear();repaint();return;}
        const float w=rows[0].width+2*port,h=rows[0].height+12;
        const float availableW=float(std::max(1,areaWidth)),availableH=float(std::max(1,areaHeight));
        const float base=juce::jlimit(.72f,1.8f,std::min(availableW/920,availableH/345));
        const float minScale=overview?.035f:std::max(.61f,.73f*base);
        zoom=juce::jlimit(minScale,base*1.22f,std::min(availableW/w,availableH/h));
        // Reserve the perpendicular scrollbar only when needed. Otherwise
        // a long single row would also scroll vertically by a few pixels.
        const int bar=viewport()?viewport()->getScrollBarThickness():0;
        const int needW=int(std::ceil(w*zoom-.001f)),needH=int(std::ceil(h*zoom-.001f));
        const int cw=std::max(needW,areaWidth-(needH>areaHeight?bar:0));
        const int ch=std::max(needH,areaHeight-(needW>areaWidth?bar:0));
        const float cy=ch/(2*zoom)-17;
        inputPort={port*.5f,cy};outputPort={cw/zoom-port*.5f,cy};
        wires.push_back({inputPort,{port,cy},0,true});
        layoutRow(0,port,cy,cw/zoom-2*port,0,true);
        wires.push_back({{cw/zoom-port,cy},outputPort,0,true});
        if(auto* v=viewport()){
            if(cw<=areaWidth&&ch<=areaHeight)v->setViewPosition(0,0);
        }
        setSize(cw,ch);
        repaint();
    }
    Box card(int i)const{
        return graph::centre(nodes[i].p.translated(0,17),nodeWidth(flow.nodes[i])-2,130);
    }
    int nodeAt(Point p)const{
        for(int i=0;i<int(nodes.size());++i)
            if(flow.nodes[i].kind!=FlowNode::Divider&&card(i).contains(p))return i;
        return -1;
    }
    int gapAt(Point p,bool drop=false)const{
        int best=-1;
        float radius=drop?34.f:20.f;
        for(int i=0;i<int(gaps.size());++i){
            if(drop&&!allowed[i])continue;
            const float distance=p.getDistanceFrom(gaps[i].p);
            if(distance<=radius){best=i;radius=distance;}
        }
        return best;
    }
    void cancel(){
        pressed=pressedGap=over=plus=-1;dragging=false;allowed.clear();
        setMouseCursor(juce::MouseCursor::NormalCursor);repaint();
    }
public:
    void setOnlineModel(int slot,String name){models[slot]=std::move(name);}
    static String title(const FlowNode& n,const Flow& data){
        if(n.kind==FlowNode::Split)return uiText("Split ","Сплит ")+String(n.slot+1);
        if(n.kind==FlowNode::Mix)return uiText("Mix ","Микс ")+String(n.slot+1);
        if(n.kind==FlowNode::PedalFX)return n.pedal.model().name;
        const auto& bank=data.banks[n.slot];
        if(n.block==Route::Amplifier)return n.external?"NAM":headNames[bank.head];
        if(n.block==Route::Cabinet)return n.external?String("IR"):CabArt::name(data.voices[n.slot]?data.voices[n.slot]+2:int(bank.values[cabType]));
        static constexpr const char* ru[]={"Гейт","Строй","Октавер","Фейзер","Фузз","Драйв",
                                           "Усилитель","Кабинет","EQ","Хорус","Дилей","Реверб"};
        return uiText(GraphBlocks::shortNames[n.block],ru[n.block]);
    }
private:
    String detail(const FlowNode& n)const{
        if(n.kind==FlowNode::Split)return "A + B";
        if(n.kind==FlowNode::Mix){
            const auto& m=flow.mixers[n.slot];
            if(m.solo)return uiText("Solo ","Соло ")+(m.solo==1?"A":"B");
            const int b=juce::roundToInt(m.blend);
            return String(100-b)+" / "+String(b);
        }
        if(!n.enabled)return uiText("Bypass","Выкл.");
        if(n.kind==FlowNode::PedalFX){
            const int entry=pedalGuide::byType(n.pedal.type);
            return pedalGuide::shortFamily[pedalGuide::entries[entry].group].text();
        }
        const auto& v=flow.banks[n.slot].values;
        switch(n.block){
            case Route::Amplifier:return uiText("Amp","Усилитель");
            case Route::Cabinet:return uiText("Cab","Кабинет");
            case Route::Equalizer:return uiText("9 bands","9 полос");
            case Route::Gate:return v[gate]<=-89.99f?uiText("Off","Выкл."):String(juce::roundToInt(v[gate]))+uiText(" dB"," дБ");
            case Route::Shift:return String(juce::roundToInt(v[transpose]))+uiText(" st"," пт");
            case Route::Phaser:return String(v[phaseSpeed],2)+uiText(" Hz"," Гц");
            case Route::Fuzz:return uiText("Gain ","Гейн ")+String(v[fuzzAmount],1);
            case Route::Drive:return uiText("Level ","Уровень ")+String(v[level],1);
            default:return pedalGuide::pathModel(n.block).model.name;
        }
    }
    void cable(Graphics& g,const Wire& w)const{
        const auto c=w.audible?colours.signal[w.lane]:colours.edge;
        graph::Path path;
        path.startNewSubPath(w.from);
        if(w.from.y==w.to.y)path.lineTo(w.to);
        else{
            const float dx=.62f*(w.to.x-w.from.x);
            path.cubicTo(w.from.translated(dx,0),w.to.translated(-dx,0),w.to);
        }
        g.setColour(c.withAlpha(.12f));graph::stroke(g,path,7);
        g.setColour(c);graph::stroke(g,path,2.4f);
    }
    void socket(Graphics& g,Point p,const char* name)const{
        const auto c=colours.signal[0];
        g.setColour(colours.dark);g.fillEllipse(graph::centre(p,37,37));
        g.setColour(c);g.drawEllipse(graph::centre(p,35,35),2);
        g.setColour(colours.edge);g.drawEllipse(graph::centre(p,26,26),2);
        graph::Path arrow;
        arrow.startNewSubPath(p.translated(-3,-6));arrow.lineTo(p.translated(3,0));arrow.lineTo(p.translated(-3,6));
        g.setColour(c);graph::stroke(g,arrow,2.5f);
        graph::label(g,graph::centre(p.translated(0,34),48,22),name,16,colours.ink);
    }
    void drawJunction(Graphics& g,Point p,bool split,Colour rim)const{
        using namespace graph;
        plate(g,centre(p,54,50),colours.panel,rim,10,1.6f);
        const float sign=split?1.f:-1.f;
        g.setColour(rim);
        g.drawLine(p.x-sign*18,p.y,p.x,p.y,2.5f);
        for(int j=0;j<2;j++){
            const auto c=colours.signal[j];
            const auto q=p.translated(sign*17,j?11.f:-11.f);
            Path line;
            line.startNewSubPath(p.translated(-3*sign,0));
            line.cubicTo(p.translated(6*sign,0),q.translated(-12*sign,0),q);
            g.setColour(c);stroke(g,line,2.5f);
            g.setColour(c);g.fillEllipse(centre(q,7,7));
        }
        g.setColour(rim);g.fillEllipse(centre(p.translated(-17*sign,0),7,7));
    }
    void drawPedal(Graphics& g,Point p,const Pedal& pedal)const{
        using namespace graph;
        const auto body=centre(p,51,78);
        const auto c=Colour(0xff000000u|pedal.model().colour);
        plate(g,body.translated(0,3),c.darker(.85f),colours.dark,6);
        g.setGradientFill(juce::ColourGradient(c.brighter(.22f),p.x-22,p.y-36,c.darker(.38f),p.x+21,p.y+36,false));
        g.fillRoundedRectangle(body,6);
        g.setColour(c.brighter(.38f));g.drawRoundedRectangle(body.reduced(1),5,1);
        for(int i=0;i<4;i++){
            const auto q=p.translated(-17.25f+11.5f*i,-26);
            const auto& d=pedal.model().controls[i];
            const float angle=4.8f*((pedal.value[i]-d.lo)/(d.hi-d.lo)-.5f);
            g.setColour(colours.dark);g.fillEllipse(centre(q,10,10));
            g.setColour(juce::Colours::white);g.drawLine(juce::Line<float>(q,q.getPointOnCircumference(4,angle)),1.3f);
        }
        g.setColour(colours.dark.withAlpha(.74f));
        for(int i=0;i<9;i++){
            const float x=p.x+(i-4)*4.f,h=2+float((int(pedal.type)+3*i)%9);
            g.drawLine(x,p.y-h-4,x,p.y+h-4,2);
        }
        g.setColour(colours.dark);g.fillEllipse(centre(p.translated(0,24),15,15));
        g.setColour(juce::Colour(0xffe6e3d6));g.fillEllipse(centre(p.translated(0,24),11,11));
        g.setColour(juce::Colour(0xff888584));g.drawEllipse(centre(p.translated(0,24),8,8),1);
    }
    void drawNode(Graphics& g,int i)const{
        using namespace graph;
        const auto& n=flow.nodes[i];
        const auto& spot=nodes[i];
        const auto c=colours.signal[spot.lane];
        const auto p=spot.p;
        const auto b=card(i);
        const bool current=i==chosen||(chosen>=0&&fork(n)&&fork(flow.nodes[chosen])&&flow.nodes[chosen].slot==n.slot),hovered=i==over&&!dragging;
        if(current||hovered)
            plate(g,b,c.withAlpha(current?.10f:.055f),c.withAlpha(current?.94f:.48f),9,current?1.8f:1.2f);
        const bool dim=(!fork(n)&&!n.enabled)||!spot.audible||(dragging&&pressed==i);
        if(dim)g.beginTransparencyLayer(.42f);
        if(fork(n))drawJunction(g,p,n.kind==FlowNode::Split,c);
        else if(n.kind==FlowNode::PedalFX)drawPedal(g,p,n.pedal);
        else hardware(g,centre(p,b.getWidth()-6,80),flow.banks[n.slot],n.block,flow.voices[n.slot],n.external,online(n)?brand:juce::Image{});
        if(dim)g.endTransparencyLayer();
        const float dy=fork(n)?39.f:54.f;
        label(g,centre(p.translated(0,dy),b.getWidth()-2,22),nodeName(n),17.5f,current?c:colours.ink);
        label(g,centre(p.translated(0,dy+18),b.getWidth()-3,18),online(n)?models[n.slot]:detail(n),14.5f,colours.muted);
    }
    void drawGap(Graphics& g,int i)const{
        using namespace graph;
        const auto& spot=gaps[i];
        const auto color=colours.signal[spot.lane];
        const bool active=plus==i||insertion==i,valid=!dragging||allowed[i];
        const float d=active?32:dragging&&valid?29:25;
        if(i>0&&i<flow.count&&!flow.nodes[i-1].unit()&&!flow.nodes[i].unit()&&
           (flow.nodes[i-1].kind==FlowNode::Split||flow.nodes[i-1].kind==FlowNode::Divider)&&
           (flow.nodes[i].kind==FlowNode::Mix||flow.nodes[i].kind==FlowNode::Divider))
            label(g,centre(spot.p.translated(0,34),112,24),uiText("Dry","Без эффекта"),16,colours.muted);
        const auto circle=centre(spot.p,d,d);
        g.setColour(active?color:colours.dark);g.fillEllipse(circle);
        g.setColour(valid?color.withAlpha(dragging||active?1.f:.74f):colours.edge);g.drawEllipse(circle,1.6f);
        const float r=active?7.f:5.5f;
        g.setColour(active?colours.dark:valid?colours.ink:colours.edge);
        g.fillRoundedRectangle(centre(spot.p,2*r,2),1);
        g.fillRoundedRectangle(centre(spot.p,2,2*r),1);
    }
public:
    std::function<void(int)> select,add;
    std::function<void(int,int)> move;

    FlowCanvas(){
        setComponentID("flowCanvas");
        setOpaque(true);setWantsKeyboardFocus(true);setViewportIgnoreDragFlag(true);
    }
    void update(const Flow& data,int selected,const graph::Palette& palette){
        bool changed=data.count!=flow.count;
        for(int i=0;!changed&&i<data.count;i++){
            const auto& a=data.nodes[i];const auto& b=flow.nodes[i];
            changed=a.kind!=b.kind||a.slot!=b.slot||a.block!=b.block||
                    (a.kind==FlowNode::PedalFX&&a.pedal.type!=b.pedal.type);
        }
        if(changed)cancel();
        flow=data;chosen=selected;colours=palette;
        setTitle(uiText("Signal chain","Цепь сигнала"));
        arrange();
    }
    void showAll(bool value){overview=value;arrange();}
    void markGap(int i){
        insertion=i;repaint();
        if(auto* v=viewport();v&&i>=0&&i<int(gaps.size())){
            auto p=gapCentre(i);
            if(!v->getViewArea().reduced(18).contains(p.toInt()))
                v->setViewPosition(juce::roundToInt(p.x)-v->getWidth()/2,juce::roundToInt(p.y)-v->getHeight()/2);
        }
    }
    void fit(int width,int height){
        if(areaWidth==width&&areaHeight==height&&!gaps.empty())return;
        areaWidth=width;areaHeight=height;arrange();
    }
    Point nodeCentre(int token)const{
        if(token<0||token>=int(nodes.size())||flow.nodes[token].kind==FlowNode::Divider)return {-1,-1};
        return nodes[token].p*zoom;
    }
    Point gapCentre(int gap)const{
        if(gap<0||gap>=int(gaps.size()))return {-1,-1};
        return gaps[gap].p*zoom;
    }
    void reveal(int token){
        auto* v=viewport();
        if(!v||nodeCentre(token).x<0)return;
        const auto b=(card(token).expanded(12)*zoom).getSmallestIntegerContainer();
        const auto a=v->getViewArea();
        if(a.isEmpty()||a.contains(b))return;
        auto offset=[](int start,int end,int pos,int size){
            return start<pos?start:end>pos+size?end-size:pos;
        };
        v->setViewPosition(offset(b.getX(),b.getRight(),a.getX(),a.getWidth()),
                           offset(b.getY(),b.getBottom(),a.getY(),a.getHeight()));
    }
    void paint(Graphics& g)override{
        using namespace graph;
        g.fillAll(colours.dark);
        if(gaps.empty())return;
        g.addTransform(juce::AffineTransform::scale(zoom));
        const auto clip=g.getClipBounds().expanded(3);
        g.setColour(colours.edge.withAlpha(.38f));
        for(int x=clip.getX()/15*15;x<clip.getRight();x+=15)
            for(int y=clip.getY()/15*15;y<clip.getBottom();y+=15)g.fillEllipse(float(x),float(y),1.6f,1.6f);
        for(const auto& w:wires)cable(g,w);
        for(const auto& tag:tags){
            const auto c=tag.audible?colours.signal[tag.lane]:colours.muted;
            const auto b=centre(tag.p,22,22);
            plate(g,b,colours.panel,c,5);
            label(g,b,tag.lane?"B":"A",16,c);
        }
        socket(g,inputPort,"IN");socket(g,outputPort,"OUT");
        for(int i=0;i<flow.count;i++)
            if(flow.nodes[i].kind!=FlowNode::Divider&&card(i).intersects(clip.toFloat()))drawNode(g,i);
        for(int i=0;i<int(gaps.size());i++)drawGap(g,i);
        if(dragging){
            const auto c=plus>=0?colours.signal[gaps[plus].lane]:colours.muted;
            const auto area=viewport()?viewport()->getViewArea().toFloat()/zoom:getLocalBounds().toFloat()/zoom;
            auto badge=centre(pointer.translated(0,pointer.y<area.getY()+60?40.f:-40.f),124,31).constrainedWithin(area);
            plate(g,badge,colours.panel,c,7,1.5f);
            label(g,badge.reduced(4,0),nodeName(flow.nodes[pressed]),17,c);
        }
    }
    void mouseMove(const juce::MouseEvent& e)override{
        const auto p=e.position/zoom;
        const int h=nodeAt(p),a=gapAt(p);
        if(h==over&&a==plus)return;
        over=h;plus=a;
        setMouseCursor(a>=0?juce::MouseCursor::PointingHandCursor:h>=0?
                       juce::MouseCursor::DraggingHandCursor:juce::MouseCursor::NormalCursor);
        repaint();
    }
    void mouseExit(const juce::MouseEvent&)override{if(!dragging){plus=over=-1;repaint();}}
    void mouseDown(const juce::MouseEvent& e)override{
        cancel();
        if(e.mods.isPopupMenu())return;
        if(isShowing())grabKeyboardFocus();
        const auto p=e.position/zoom;
        pressedGap=plus=gapAt(p);
        if(pressedGap<0)pressed=over=nodeAt(p);
    }
    void mouseDrag(const juce::MouseEvent& e)override{
        if(pressed<0)return;
        if(!dragging){
            if(e.getDistanceFromDragStart()<(e.source.isTouch()?8:4))return;
            allowed.resize(gaps.size());
            for(int i=0;i<int(gaps.size());++i)
                allowed[i]=i!=pressed&&i!=pressed+1&&flow.canMove(pressed,i);
            dragging=true;beginDragAutoRepeat(40);
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        }
        pointer=e.position/zoom;
        if(auto* v=viewport()){
            const auto p=e.getEventRelativeTo(v).getPosition();
            if(v->autoScroll(p.x,p.y,22,16))pointer=getLocalPoint(v,p).toFloat()/zoom;
        }
        plus=gapAt(pointer,true);
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e)override{
        const auto p=e.position/zoom;
        const int token=pressed,gap=pressedGap;
        const bool dragged=dragging;
        const int dest=gapAt(p,dragged);
        cancel();
        if(dragged){
            if(dest>=0&&move)move(token,dest);
        }else if(gap>=0&&gap==dest&&add)add(gap);
        else if(token>=0&&token==nodeAt(p)&&select)select(token);
    }
    bool keyPressed(const juce::KeyPress& k)override{
        if(k!=juce::KeyPress::escapeKey||(pressed<0&&pressedGap<0))return false;
        cancel();return true;
    }
    void visibilityChanged()override{if(!isVisible())cancel();}
    void focusLost(FocusChangeType)override{cancel();}
};
}
