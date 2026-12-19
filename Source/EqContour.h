#pragma once
#include "AudioMath.h"

namespace rift {
// A stroke lives on a log-frequency axis. Endpoints fade back to unity
// unless they reach an edge. Positions survive changes of sample rate.
struct EqContour {
    static constexpr int capacity=16;
    struct Point {float x=0,db=0;};
    std::array<Point,capacity> points{};
    int size=0;
    float amount=1;
    bool active=true;
    bool valid()const noexcept{
        if(size<0||size==1||size>capacity||!(amount>=0&&amount<=2))return false;
        for(int i=0;i<capacity;++i){
            auto p=points[i];
            if(!(p.x>=0&&p.x<=1&&std::abs(p.db)<=18))return false;
            if(i&&i<size&&p.x-points[i-1].x<.0005f)return false;
        }
        return true;
    }
    float at(float x)const noexcept{
        if(size<2)return 0;
        const float fade=std::clamp(.18f*(points[size-1].x-points[0].x),.025f,.06f);
        int i=0;while(i<size&&points[i].x<x)++i;
        const auto a=i?points[i-1]:Point{points[0].x-fade,0};
        const auto b=i<size?points[i]:Point{points[i-1].x+fade,0};
        const float width=b.x-a.x,t=std::clamp((x-a.x)/width,0.f,1.f);
        // Shape-preserving Hermite interpolation keeps peaks between anchors bounded.
        auto slope=[&](int j){
            if(j<=0||j>=size-1)return 0.f;
            const auto l=points[j-1],m=points[j],r=points[j+1];
            const float p=(m.db-l.db)/(m.x-l.x),q=(r.db-m.db)/(r.x-m.x);
            return p*q>0?2*p*q/(p+q):0.f;
        };
        return amount*(mix(a.db,b.db,t*t*(3-2*t))+width*t*(1-t)*((1-t)*slope(i-1)-t*slope(i)));
    }
};

// Fixed-size stroke recorder. Backtracking overwrites the crossed portion.
// Fit the largest remaining error first, independent of pointer event rate.
struct EqInk {
    static constexpr int resolution=512;
    float db[resolution+1]{};
    int left=0,right=0,last=0;
    static int bin(float x){return int(std::round(std::clamp(x,0.f,1.f)*resolution));}
    void start(float x,float y){left=right=last=bin(x);db[last]=y;}
    void line(float x,float y){
        int next=bin(x);
        const float prev=db[last];
        if(last!=next)for(int j=std::min(last,next);j<=std::max(last,next);++j)
            db[j]=mix(prev,y,float(j-last)/(next-last));
        db[next]=y;
        last=next;left=std::min(left,next);right=std::max(right,next);
    }
    EqContour finish()const{
        EqContour c;
        if(right-left<2)return c;
        auto point=[&](int j){return EqContour::Point{float(j)/resolution,db[j]};};
        c.size=2;c.points[0]=point(left);c.points[1]=point(right);
        while(c.size<c.capacity){
            float worst=.48f;int at=-1;
            for(int j=left+1;j<right;++j){
                const float err=std::abs(db[j]-c.at(float(j)/resolution));
                if(err>worst){worst=err;at=j;}
            }
            if(at<0)break;
            int k=c.size++;
            while(k>0&&c.points[k-1].x>float(at)/resolution){c.points[k]=c.points[k-1];--k;}
            c.points[k]=point(at);
        }
        return c;
    }
};
}
