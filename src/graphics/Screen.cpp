#include "Screen.h"
#include "Map.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <algorithm>

namespace atc {
namespace {
constexpr Color white=rgb(0xf1f8ff), soft=rgb(0xaec4d7), panel=rgb(0x091b2d);
constexpr Color edge=rgb(0x28465e), cyan=rgb(0x40dcff), green=rgb(0x60e5b1);
constexpr Color colors[]={cyan,rgb(0xffc070),rgb(0xb8aeff)};

void tower(Canvas& g,int x,int y) {
    g.line(x,y-9,x,y-5,cyan,1.5f);
    const Point cabin[]={{x-9.f,y-6.f},{x+9.f,y-6.f},{x+5.f,y+1.f},{x-5.f,y+1.f}};
    g.polygon(cabin,4,cyan);
    g.rect({x-4,y+2,8,2},cyan);
    g.rect({x-2,y+4,4,5},cyan);
    g.rect({x-6,y+9,12,1},cyan);
}

void header(Canvas& g,const Scene& scene) {
    g.rect({0,0,Width,MapTop},panel);
    g.rect({0,MapTop-1,Width,1},edge);
    tower(g,19,14);
    g.text(36,20,"Port Alder",Font::Title,white);
    for (int x : {135,264,374}) g.rect({x,7,1,16},edge);
    g.text(147,19,"RWY 07",Font::Bold,white);
    g.dot(214,14,3.5f,green);
    g.text(222,19,"OPEN",Font::Small,green);
    g.text(274,19,"Next",Font::Small,soft);
    g.text(307,19,scene.flights[0].callsign,Font::Bold,white);
    uint32_t sec=(14*3600+32*60+scene.ms/1000)%86400;
    char clock[12];
    snprintf(clock,sizeof(clock),"%02d:%02d:%02d",int(sec/3600),int(sec/60%60),int(sec%60));
    g.text(386,19,clock,Font::Bold,white);
    g.text(461,19,"Z",Font::Small,soft);
}

// The same silhouette is used in the flight strip and on the map.
void jet(Canvas& g,Point pos,float angle,float scale,Color color) {
    constexpr Point design[]={{12,0},{10,-1.4f},{4,-1.8f},{-2,-10},{-4,-10},
        {-1.5f,-1.7f},{-7,-1.2f},{-9.5f,-4},{-11,-4},{-10,0},{-11,4},
        {-9.5f,4},{-7,1.2f},{-1.5f,1.7f},{-4,10},{-2,10},{4,1.8f},{10,1.4f}};
    const float c=cosf(angle)*scale,s=sinf(angle)*scale;
    Point pts[18];
    for (int i=0;i<18;++i)
        pts[i]={pos.x+c*design[i].x-s*design[i].y,pos.y+s*design[i].x+c*design[i].y};
    g.polygon(pts,18,color);
    for (int i=0;i<18;++i) {
        auto p=pts[i],q=pts[(i+1)%18];
        g.line(p.x,p.y,q.x,q.y,color,0.9f);
    }
}

void stripIcon(Canvas& g, int x, int id) {
    constexpr float angles[]={0.39f,-0.42f,0};
    jet(g,{float(x),244.f},angles[id],0.88f,colors[id]);
    if (id!=2) g.line(x-10,256,x+10,256,colors[id],1.7f);
}

void bar(Canvas& g,const Scene& scene,int selected) {
    g.rect({0,MapBottom,Width,Height-MapBottom},panel);
    g.rect({0,MapBottom,Width,1},edge);
    if (selected<0) {
        for (int i=0;i<FlightCount;++i) {
            int x=i*160;
            auto& f=scene.flights[i];
            if (i) g.rect({x,230,1,32},edge);
            stripIcon(g,x+23,i);
            g.text(x+43,243,f.callsign,Font::Title,white);
            g.text(x+43,260,f.phase,Font::Body,soft);
            g.line(x+143,241,x+147,246,soft,1.5f);
            g.line(x+143,251,x+147,246,soft,1.5f);
        }
        return;
    }
    const auto& f=scene.flights[selected];
    g.rect({0,MapBottom,Width,2},cyan);
    stripIcon(g,21,selected);
    g.text(40,243,f.callsign,Font::Title,white);
    g.text(40,260,f.phase,Font::Body,soft);
    const char* captions[]={"HDG","ALT / FT","SPD / KT"};
    const int columns[]={164,244,342};
    int data[]={f.heading(),f.altitudeFt,f.speedKt};
    for (int i=0;i<3;++i) {
        char number[12];
        snprintf(number,sizeof(number),i==0?"%03d":"%d",data[i]);
        int x=columns[i];
        g.text(x,240,captions[i],Font::Small,soft);
        g.text(x,260,number,Font::Title,white);
        if (i==0) g.circle(x+34,250,2,white,1.3f);
    }
    g.rect({426,231,1,31},edge);
    g.line(447,240,460,253,white,2);
    g.line(460,240,447,253,white,2);
}

void route(Canvas& g,const Scene& scene,int id) {
    // Draw a broken route from the aircraft to its last waypoint, with an
    // explicit extension along the runway for a pending departure.
    Point start=scene.flights[id].pos;
    float phase=(id==1)?0:scene.phase;
    for (int i=1;i<=48;++i) {
        float t=i/48.f;
        Point p=trackPosition(id,phase+(1-phase)*t);
        if (id==1 && i>6) p={188+float(i-6)*2.72f,145-float(i-6)*1.21f};
        if ((i-1)%4<2) g.line(start.x,start.y,p.x,p.y,cyan,1.8f);
        start=p;
    }
    if (id==0) {
        for (int n=0;n<5;++n) {
            float x=155+n*7.f, y=160-n*3.12f;
            g.line(x,y,x+3.5f,y-1.56f,cyan,1.8f);
        }
        start={190,144.4f};
    }
    g.circle(start.x,start.y,4,cyan,1.6f);
}

void aircraft(Canvas& g,const Scene& scene,int id,bool active) {
    const auto& f=scene.flights[id];
    const Point p=f.pos;
    Color tint=active?cyan:colors[id];
    if (id!=1) {
        const float step=id==0?0.046f:0.027f;
        for (int k=1;k<=5;++k) {
            if (scene.phase-step*k<0) break;
            Point prev=trackPosition(id,scene.phase-step*k);
            g.dot(prev.x,prev.y,2.1f-0.24f*k,tint);
        }
    }
    const Box b=f.label;
    float x=roundf(p.x),y=roundf(p.y);
    float dx=b.x+b.w*0.5f-x,dy=b.y+b.h*0.5f-y;
    float d=sqrtf(dx*dx+dy*dy);
    g.line(x+dx*13/d,y+dy*13/d,x+dx,y+dy,tint);
    if (active) {
        int r=16+int(roundf(1.5f*sinf(scene.ms*0.006f)));
        for (int a : {-1,1}) for (int side : {-1,1}) {
            g.line(x+a*r,y+side*r,x+a*(r-6),y+side*r,cyan,2);
            g.line(x+a*r,y+side*r,x+a*r,y+side*(r-6),cyan,2);
        }
    }
    jet(g,p,f.angle,1.18f,rgb(0x061522));
    jet(g,p,f.angle,1,tint);

    g.roundRect(b,5,active?cyan:rgb(0x3b5971));
    g.roundRect({b.x+1,b.y+1,b.w-2,b.h-2},4,active?rgb(0x0e3950):rgb(0x091c30));
    g.rect({b.x+1,b.y+4,3,b.h-8},tint);
    g.text(b.x+9,b.y+14,f.callsign,Font::Bold,white);
    char details[22];
    if (id==1) snprintf(details,sizeof(details),"GND   0kt");
    else snprintf(details,sizeof(details),"%d' %dkt",f.altitudeFt,f.speedKt);
    g.text(b.x+9,b.y+29,details,Font::Small,soft);
}
} // namespace

void Screen::begin() {
    Canvas background(map);
    drawMap(background);
    invalid=true;
}

void Screen::paint(const Scene& scene, int selected, bool drawHeader, bool drawBar) {
    // Restore only the old symbols. Tiles at the edges share rows with the
    // status and command bars, so clip the restore to the map.
    if (invalid) {
        previous.mark(0,0,Width,Height);
        drawHeader=drawBar=true;
        invalid=false;
    }
    previous.visit([&](Box b) {
        for (int y=std::max(b.y,MapTop); y<std::min(b.y+b.h,MapBottom); ++y) {
            int at=y*Width+b.x;
            memcpy(frame+at,map+at,b.w*sizeof(Color));
        }
    });
    changed=previous;
    previous=Damage{};
    Canvas g(frame,&previous);
    g.clip(MapTop,MapBottom);
    if (selected>=0) route(g,scene,selected);
    for (int i=0;i<FlightCount;++i)
        if (i!=selected) aircraft(g,scene,i,false);
    if (selected>=0) aircraft(g,scene,selected,true);
    for (int i=0;i<Damage::bands;++i) changed.bits[i]|=previous.bits[i];
    Canvas chrome(frame);
    if (drawHeader) {
        header(chrome,scene);
        changed.mark(0,0,Width,MapTop);
    }
    if (drawBar) {
        bar(chrome,scene,selected);
        changed.mark(0,MapBottom,Width,Height);
    }
}

void Screen::testPattern(int target, uint32_t heap, uint32_t psram) {
    invalid=true;
    Canvas g(frame);
    g.rect({0,0,Width,Height},panel);
    g.text(115,26,"Display and touch check",Font::Title,white);
    constexpr Color swatches[]={rgb(0xff0000),rgb(0x00ff00),rgb(0x0000ff),
        cyan,rgb(0xff00ff),rgb(0xffff00),white,rgb(0x808080),rgb(0)};
    for (int i=0;i<9;++i) g.rect({60+i*40,47,40,26},swatches[i]);
    for (int i=0;i<360;++i) g.rect({60+i,75,1,9},rgb(uint32_t(255*i/359)*0x010101));
    for (int i=0;i<5;++i) {
        Point p=Targets[i];
        Color c=i==target ? cyan : i<target ? green : edge;
        g.circle(p.x,p.y,19,c,2);
        g.line(p.x-10,p.y,p.x+10,p.y,c);
        g.line(p.x,p.y-10,p.x,p.y+10,c);
    }
    char text[80];
    auto centerText=[&](int y,const char* s,Color c) {
        g.text((Width-g.measure(s,Font::Bold))/2,y,s,Font::Bold,c);
    };
    if (target<5) snprintf(text,sizeof(text),"Tap the cyan target  %d / 5",target+1);
    else snprintf(text,sizeof(text),"All five targets passed");
    centerText(183,text,target<5?white:green);
    snprintf(text,sizeof(text),"Heap %lu KiB    PSRAM %lu KiB free",
             (unsigned long)(heap/1024),(unsigned long)(psram/1024));
    centerText(208,text,soft);
    auto button=[&](Box b,const char* label,Color color) {
        g.roundRect(b,8,color);
        g.text(b.x+(b.w-g.measure(label,Font::Bold))/2,b.y+27,label,Font::Bold,white);
    };
    button(SpeakerButton,"Test speaker",rgb(0x066885));
    button(BackButton,"Back to radar",rgb(0x21465b));
}
} // namespace atc
