#include "Labels.h"
#include <algorithm>
#include <cstdlib>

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

void placeLabels(const Flight* flights, Box* labels, const Point* path, int count, const Point* hazard) {
    // Give the stationary aircraft first choice, so passing labels can't
    // dislodge it. Break ties by anchor order instead of changing distance.
    constexpr int order[]={1,0,2};
    constexpr Pixel preferred[]={{-20,-64},{23,16},{-110,-43}};
    constexpr Pixel other[]={{-110,16},{24,-43},{-43,-64},{-43,29},
                             {-110,-43},{24,16},{-110,-17},{24,-17}};
    constexpr int unplaced=1000;
    Pixel p[FlightCount];
    for (int i=0;i<FlightCount;++i) {
        const Point pos=flights[order[i]].pos;
        p[i]={int(pos.x+0.5f),int(pos.y+0.5f)};
    }

    for (int i=0;i<FlightCount;++i) {
        const Pixel a=p[i];
        int best=unplaced;
        auto consider=[&](int x,int y,int score) {
            Box box{std::clamp(x,margin,Width-W-margin),
                    std::clamp(y,MapTop+margin,MapBottom-H-margin),W,H};
            const Pixel b=center(box);
            for (int j=0;j<FlightCount;++j) {
                const Pixel c=p[j];
                if (box.contains(c.x,c.y,22)) return;
                if (i!=j && intersects(a,b,{c.x,c.y,0,0},12)) score+=4;
                if (j>=i) continue;
                const Box placed=labels[order[j]];
                const Pixel d=center(placed);
                if (std::abs(d.x-b.x)<W+5 && std::abs(d.y-b.y)<H+5) return;
                if (crosses(a,b,c,d) || intersects(a,b,placed,2)
                        || intersects(c,d,box,2)) score+=8;
            }
            if (intersects({188,145},{296,97},box,7)) score+=2;
            if (hazard && box.contains(int(hazard->x),int(hazard->y),15)) score+=20;
            // Prefer anchors that leave the selected route and its tip clear.
            for (int k=3;k<count;k+=4) {
                if (box.contains(int(path[k].x),int(path[k].y),6)) score+=5;
            }
            if (box.x<75 && box.y<87) ++score;
            if (score<best) {
                best=score;
                labels[order[i]]=box;
            }
        };
        const Pixel first=preferred[order[i]];
        consider(a.x+first.x,a.y+first.y,0);
        for (auto offset:other) {
            if (!best) break;
            consider(a.x+offset.x,a.y+offset.y,0);
        }
        // A cluster at a corner can exhaust every local anchor. Each of the
        // three symbols and two earlier labels blocks at most two columns
        // and two rows. Covering this 5 x 4 grid would need six obstacles.
        if (best==unplaced) {
            for (int y=MapTop+6;y+H<MapBottom;y+=47)
                for (int x=5;x+W<Width;x+=96)
                    consider(x,y,std::abs(a.x-x-W/2)+std::abs(a.y-y-H/2));
        }
    }
}
} // namespace atc
