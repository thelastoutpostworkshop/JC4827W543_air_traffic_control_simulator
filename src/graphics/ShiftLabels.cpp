#include "ShiftLabels.h"
#include <algorithm>
#include <cstdlib>

namespace atc {
namespace {
constexpr int W=86,H=35;
struct Pixel { int x,y; };
Pixel pixel(Point p) { return {int(p.x+0.5f),int(p.y+0.5f)}; }
Pixel center(Box b) { return {b.x+W/2,b.y+H/2}; }

// Project the segment and box onto the screen axes and segment normal.
bool intersects(Pixel a,Pixel b,Box box,int pad) {
    const int dx=b.x-a.x,dy=b.y-a.y;
    const int x=box.x*2+box.w-a.x-b.x,y=box.y*2+box.h-a.y-b.y;
    const int w=box.w+2*pad,h=box.h+2*pad;
    return std::abs(x)<=w+std::abs(dx) && std::abs(y)<=h+std::abs(dy) &&
        std::abs(x*dy-y*dx)<=w*std::abs(dy)+h*std::abs(dx);
}

int side(Pixel a,Pixel b,Pixel c) {
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
bool cross(Pixel a,Pixel b,Pixel c,Pixel d) {
    return (side(a,b,c)<0)!=(side(a,b,d)<0) && (side(c,d,a)<0)!=(side(c,d,b)<0);
}
} // namespace

void layoutShift(const Shift& s,Pose* poses,Box* labels) {
    int order[ShiftCount],count=0;
    Pixel points[ShiftCount];
    // Reserve separate taxi positions for each departure. Move back from
    // the entrance while the runway or its warning ring is in use.
    const bool back=s.occupant()>=0 || s.warning.kind==Risk::Departure;
    for (int id=0;id<ShiftCount;++id) {
        const auto& f=s.flights[id];
        labels[id]={};
        poses[id]={};
        if (!f.visible()) continue;
        poses[id]=s.pose(id);
        if (f.state==State::Ready || f.state==State::Queued) {
            if (count || back) poses[id].pos={215.f+40*count,167.f-18*count};
            order[count++]=id;
        }
        points[id]=pixel(poses[id].pos);
    }
    // Anchor parked aircraft first. Focus changes never reshuffle labels.
    const int parked=count;
    for (int id=0;id<ShiftCount;++id) {
        const auto& f=s.flights[id];
        if (f.arriving() || f.state==State::Rolling) order[count++]=id;
    }
    const Pixel target=pixel(s.warning.point);
    for (int n=0;n<count;++n) {
        const int id=order[n];
        const Pixel a=points[id];
        int best=100000;
        auto consider=[&](int x,int y,int cost) {
            const Box box{std::clamp(x,3,Width-W-3),std::clamp(y,MapTop+3,MapBottom-H-3),W,H};
            if (s.warning.active() && box.contains(target.x,target.y,16)) return;
            const Pixel b=center(box);
            for (int j=0;j<ShiftCount;++j) {
                if (!s.flights[j].visible()) continue;
                const Pixel c=points[j];
                if (box.contains(c.x,c.y,21)) return;
                if (id!=j && intersects(a,b,{c.x,c.y,0,0},12)) cost+=50;
                if (j==id || !labels[j].w) continue;
                const Pixel d=center(labels[j]);
                if (std::abs(b.x-d.x)<W+4 && std::abs(b.y-d.y)<H+4) return;
                if (cross(a,b,c,d) || intersects(a,b,labels[j],2) || intersects(c,d,box,2))
                    cost+=80;
            }
            if (intersects({188,145},{296,97},box,7)) cost+=35;
            if (box.x<75 && box.y<87) cost+=10;
            if (cost<best) {
                best=cost;
                labels[id]=box;
            }
        };
        // Keep each pilot's preferred side until another symbol gets close.
        const Pixel preferred=Schedule[id].departure?Pixel{24,16}:
                              id==FuelFlight?Pixel{24,-43}:Pixel{-20,-64};
        if (n>0 && n<parked) consider(321,182-44*n,0);
        if (best) consider(a.x+preferred.x,a.y+preferred.y,0);
        constexpr Pixel anchors[]={{-110,16},{24,-43},{-43,-64},{-43,29},
                                   {-110,-43},{24,16},{-110,-17},{24,-17}};
        for (auto offset:anchors) {
            if (best==0) break;
            consider(a.x+offset.x,a.y+offset.y,0);
        }
        // A missed clearance can leave all seven flights on the map. Search
        // farther afield only if all adjacent anchors are unavailable.
        if (!labels[id].w) {
            for (int y=MapBottom-H-3;y>MapTop-6;y-=9)
                for (int x=Width-W-3;x>-9;x-=12)
                    consider(x,y,std::abs(x+W/2-a.x)+std::abs(y+H/2-a.y));
        }
    }
}
} // namespace atc
