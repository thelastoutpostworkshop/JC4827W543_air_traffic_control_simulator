#include "DiversionMap.h"
#include <algorithm>
#include <iterator>

namespace atc {
namespace {
constexpr Color dark=rgb(0x071725);

void ridge(Canvas& g,bool risk) {
    const Color edge=risk?rgb(0xff6267):rgb(0xf4b761);
    const Color hatch=risk?rgb(0xae4d55):rgb(0x917145);
    // Clip diagonal strokes to the same convex boundary used by the pilot.
    // Rain echoes remain visible between the strokes.
    for (int k=116;k<254;k+=8) {
        float left=Width,right=0;
        Point a=Ridge[std::size(Ridge)-1];
        for (Point b:Ridge) {
            const float u=a.x+a.y,v=b.x+b.y;
            if ((u>k)!=(v>k)) {
                const float x=a.x+(b.x-a.x)*(k-u)/(v-u);
                left=std::min(left,x);
                right=std::max(right,x);
            }
            a=b;
        }
        if (right>left) g.line(left,k-left,right,k-right,hatch,0.85f);
    }
    for (Color ink:{dark,edge}) {
        Point a=Ridge[std::size(Ridge)-1];
        for (Point b:Ridge) {
            g.line(a.x,a.y,b.x,b.y,ink,ink==dark?3.8f:1.7f);
            a=b;
        }
    }
    g.roundRect({92,41,86,23},5,risk?rgb(0x531d2d):rgb(0x222332));
    constexpr Point peaks[]={{97,59},{105,46},{109,53},{112,49},{117,59}};
    g.polygon(peaks,5,edge);
    constexpr Point cap[]={{101,53},{105,46},{109,53},{105,51}};
    g.polygon(cap,4,rgb(0xfff1da));
    g.text(120,57,"3000 ft",Font::Bold,risk?rgb(0xffb9bd):rgb(0xffda9b));
}

void fix(Canvas& g,bool captured) {
    const Color mint=captured?rgb(0x8affc0):rgb(0x3adfc9);
    // Mirror a quarter arc to draw a two-tone ring without per-frame trig.
    constexpr Point arc[]={{1,0},{0.981f,0.195f},{0.924f,0.383f},{0.831f,0.556f},
        {0.707f,0.707f},{0.556f,0.831f},{0.383f,0.924f},{0.195f,0.981f},{0,1}};
    for (Color ink:{dark,mint}) {
        for (int sx:{-1,1}) for (int sy:{-1,1}) {
            Point a{Bay.x+sx*BayRadius,Bay.y};
            for (unsigned i=1;i<std::size(arc);++i) {
                Point b{Bay.x+sx*BayRadius*arc[i].x,Bay.y+sy*BayRadius*arc[i].y};
                g.line(a.x,a.y,b.x,b.y,ink,ink==dark?4.f:captured?2.3f:1.5f);
                a=b;
            }
        }
    }
    for (int r:{9,7,4}) {
        const Point diamond[]={{Bay.x,Bay.y-r},{Bay.x+r,Bay.y},{Bay.x,Bay.y+r},{Bay.x-r,Bay.y}};
        g.polygon(diamond,4,r==7?mint:dark);
    }
    g.dot(Bay.x,Bay.y,1.6f,mint);
    const int x=int(Bay.x),y=int(Bay.y)+BayRadius+3;
    g.roundRect({x-18,y,36,17},4,captured?mint:dark);
    g.text(x-g.measure("BAY",Font::Bold)/2,y+13,"BAY",Font::Bold,captured?dark:mint);
}
} // namespace

void diversionMap(Canvas& g,bool showFix,bool captured,bool risk) {
    ridge(g,risk);
    if (showFix) fix(g,captured);
}
} // namespace atc
