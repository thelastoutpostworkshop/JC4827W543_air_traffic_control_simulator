#include "Labels.h"
#include "../simulation/Airfield.h"
#include <algorithm>
#include <cstdlib>
#include <climits>

namespace atc {
namespace {
constexpr int W=86, H=35, margin=3;
struct Pixel { int x,y; };
Pixel center(Box b) { return {b.x+W/2,b.y+H/2}; }

// Separate a segment and a rectangle along x, y or the segment's normal.
// This keeps leaders out of neighbouring labels and labels off the runway.
bool intersects(Pixel a, Pixel b, Box box, int pad) {
    const int dx=b.x-a.x, dy=b.y-a.y;
    const int x=box.x*2+box.w-a.x-b.x, y=box.y*2+box.h-a.y-b.y;
    const int w=box.w+2*pad, h=box.h+2*pad;
    return std::abs(x)<=w+std::abs(dx) && std::abs(y)<=h+std::abs(dy)
        && std::abs(x*dy-y*dx)<=w*std::abs(dy)+h*std::abs(dx);
}

int side(Pixel a, Pixel b, Pixel c) {
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}

bool crosses(Pixel a,Pixel b,Pixel c,Pixel d) {
    return (side(a,b,c)<0)!=(side(a,b,d)<0) && (side(c,d,a)<0)!=(side(c,d,b)<0);
}

} // namespace

void arrangeLabels(const LabelTarget* targets,int size,Box* labels,LabelTrack* tracks,
                   uint32_t ms,const Point* hazard,const Point* path,int count,bool lakeField) {
    constexpr Pixel anchors[]={{-110,16},{24,-43},{-43,-64},{-43,29},
                               {-110,-43},{24,16},{-110,-17},{24,-17}};
    constexpr int pad=21,space=4,warningPad=16;
    const Pixel alert=hazard?Pixel{int(hazard->x+0.5f),int(hazard->y+0.5f)}:Pixel{};
    const auto hidesTip=[&](Box b) {
        return count && b.contains(int(path[count-1].x),int(path[count-1].y),4);
    };
    for (int i=0;i<size;++i) {
        const auto& t=targets[i];
        const Pixel a={t.x,t.y};
        Box& result=labels[t.id];
        const bool known=tracks && tracks[t.id].code==t.code;
        // Follow the existing attachment point. When another track approaches,
        // slide along its exclusion box instead of flipping to the other side.
        Pixel follow{a.x+t.offsetX,a.y+t.offsetY};
        if (known) {
            const auto& old=tracks[t.id];
            follow={result.x+a.x-old.x,result.y+a.y-old.y};
        }
        const bool sameTick=known && tracks[t.id].ms==ms;
        const int move=known && !sameTick?std::clamp(int((ms-tracks[t.id].ms)/15),1,5):0;
        int best=INT_MAX;
        int buffer=0;
        auto consider=[&](int x,int y,int preference=0) {
            const Box b{std::clamp(x,margin,Width-W-margin),
                        std::clamp(y,MapTop+margin,MapBottom-H-margin),W,H};
            const Pixel end=center(b);
            if (hazard && b.contains(alert.x,alert.y,warningPad+buffer)) return;
            if (lakeField) {
                constexpr auto badge=lake::Badge;
                if (b.x<badge.x+badge.w+buffer && b.x+W>badge.x-buffer &&
                    b.y<badge.y+badge.h+buffer && b.y+H>badge.y-buffer) return;
                if (b.contains(int(lake::Gate.x),int(lake::Gate.y),10+buffer)) return;
            }
            int cost=preference;
            if (hidesTip(b)) cost+=50000;
            if (known) {
                const int dx=b.x-follow.x,dy=b.y-follow.y;
                cost+=12*(dx*dx+dy*dy);
                if (cost>=best) return;
                // Gradually shorten a leader after traffic has pushed it away.
                const int extra=std::max(0,std::max(std::abs(end.x-a.x)-72,std::abs(end.y-a.y)-52));
                cost+=extra*extra;
            }
            for (int j=0;j<size;++j) {
                const auto& other=targets[j];
                const Pixel c={other.x,other.y};
                if (b.contains(c.x,c.y,pad+buffer)) return;
                if (j!=i && intersects(a,end,{c.x,c.y,0,0},12)) cost+=50;
                if (j>=i) continue;
                const Box placed=labels[other.id];
                const Pixel d=center(placed);
                if (std::abs(d.x-end.x)<W+space+buffer && std::abs(d.y-end.y)<H+space+buffer) return;
                if (crosses(a,end,c,d) || intersects(a,end,placed,2)
                        || intersects(c,d,b,2)) cost+=80;
            }
            if (lakeField) {
                constexpr Point start=lake::Threshold, end=lake::field(59,0);
                if (intersects({int(start.x),int(start.y)},{int(end.x),int(end.y)},b,7)) cost+=35;
            } else if (intersects({188,145},{296,97},b,7)) cost+=35;
            for (int k=3;k<count;k+=4)
                if (b.contains(int(path[k].x),int(path[k].y),6)) cost+=12;
            if (b.x<75 && b.y<87) cost+=10;
            if (cost<best) {
                best=cost;
                result=b;
            }
        };
        // Try the nearest point along each edge, plus corners when looking
        // ahead. A box squeezed by two neighbours may need a diagonal exit.
        auto edges=[&](int left,int right,int top,int bottom) {
            consider(left,follow.y);
            consider(right,follow.y);
            consider(follow.x,top);
            consider(follow.x,bottom);
            if (buffer) {
                consider(left,top);
                consider(left,bottom);
                consider(right,top);
                consider(right,bottom);
            }
        };
        auto nearby=[&] {
            const int p=pad+buffer, gap=space+buffer;
            for (int j=0;j<size;++j) {
                const auto& c=targets[j];
                edges(c.x-W-p,c.x+p+1,c.y-H-p,c.y+p+1);
                if (j>=i) continue;
                const Box b=labels[c.id];
                edges(b.x-W-gap,b.x+W+gap,b.y-H-gap,b.y+H+gap);
            }
            if (hazard) {
                const int r=warningPad+buffer;
                edges(alert.x-W-r,alert.x+r+1,alert.y-H-r,alert.y+r+1);
            }
            if (lakeField) {
                constexpr auto b=lake::Badge;
                edges(b.x-W-gap,b.x+b.w+gap,b.y-H-gap,b.y+b.h+gap);
                const int r=10+buffer,x=int(lake::Gate.x),y=int(lake::Gate.y);
                edges(x-W-r,x+r+1,y-H-r,y+r+1);
            }
        };
        if (known) {
            // Plan five pixels ahead of a collision. Take a small step toward
            // open space, then validate it against the actual clearances.
            if (move) {
                buffer=5;
                consider(follow.x,follow.y);
                if (best==INT_MAX) {
                    nearby();
                    if (best==INT_MAX) for (auto offset:anchors)
                        consider(a.x+offset.x,a.y+offset.y);
                    if (best!=INT_MAX) {
                        follow.x+=std::clamp(result.x-follow.x,-move,move);
                        follow.y+=std::clamp(result.y-follow.y,-move,move);
                    }
                }
                buffer=0;
                best=INT_MAX;
            }
            consider(follow.x,follow.y);
            // A command can update a taxi position without advancing time.
            // Always record the new position, even if no slide is needed.
            if (best==INT_MAX || hidesTip(result) || (best>0 && !sameTick)) {
                auto nearer=[&](int v,int goal) { return v+std::clamp(goal-v,-move,move); };
                consider(nearer(follow.x,a.x-W/2),follow.y);
                consider(follow.x,nearer(follow.y,a.y-H/2));
                if (count) {
                    const int ty=int(path[count-1].y);
                    consider(follow.x,ty-H-5);
                    consider(follow.x,ty+6);
                }
                if (best==INT_MAX || (count && hidesTip(result))) nearby();
            }
        }
        if (best==INT_MAX) {
            consider(a.x+t.offsetX,a.y+t.offsetY);
            for (auto offset:anchors) {
                if (!best) break;
                consider(a.x+offset.x,a.y+offset.y);
            }
        }
        // If forced to change sides, look for a roomier attachment between
        // the last box and the aircraft. This avoids two jumps in succession.
        if (known && best!=INT_MAX &&
            (std::abs(result.x-follow.x)>24 || std::abs(result.y-follow.y)>24)) {
            const int previousCost=best;
            buffer=12;
            best=INT_MAX;
            follow={(follow.x+a.x-W/2)/2,(follow.y+a.y-H/2)/2};
            nearby();
            if (best==INT_MAX) best=previousCost;
            buffer=0;
        }
        // Dense clusters can exhaust the local anchors.
        if (best==INT_MAX) {
            for (int y=MapBottom-H-3;y>MapTop-6;y-=9)
                for (int x=Width-W-3;x>-9;x-=12)
                    consider(x,y,std::abs(x+W/2-a.x)+std::abs(y+H/2-a.y));
        }
        if (tracks) tracks[t.id]={t.code,a.x,a.y,ms};
    }
}

void placeLabels(const Flight* flights,Box* labels,const Point* path,int count,
                 const Point* hazard,LabelTrack* tracks,uint32_t ms,bool priorityFinal) {
    LabelTarget targets[FlightCount];
    int n=0;
    auto add=[&](int id,int dx,int dy) {
        const auto& f=flights[id];
        targets[n++]={id,f.callsign,int(f.pos.x+0.5f),int(f.pos.y+0.5f),dx,dy};
    };
    add(Departure,30,16);
    add(Arrival,-20,-64);
    // The emergency final crosses BAY. Start its tag above the runway so it
    // doesn't get trapped between the waypoint and the departure strip.
    if (priorityFinal) add(Overflight,100,-132);
    else if (flights[Overflight].pos.x+30+W>Width-margin) add(Overflight,-115,-20);
    else add(Overflight,30,-43);
    arrangeLabels(targets,n,labels,tracks,ms,hazard,path,count);
}
} // namespace atc
