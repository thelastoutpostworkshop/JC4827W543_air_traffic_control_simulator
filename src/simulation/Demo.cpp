#include "Demo.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
struct Path { Point a,b,c,d; };
constexpr Path paths[] = {
    {{28,155}, {58,209}, {101,184}, {155,160}},
    {{201,155}, {196,151}, {193,150}, {188,145}},
    {{186,49}, {316,46}, {413,64}, {459,193}}
};
}

Point trackPosition(int id, float phase) {
    const auto& p = paths[id];
    const float u = 1-phase;
    const float a=u*u*u, b=3*u*u*phase, c=3*u*phase*phase, d=phase*phase*phase;
    return {a*p.a.x+b*p.b.x+c*p.c.x+d*p.d.x, a*p.a.y+b*p.b.y+c*p.c.y+d*p.d.y};
}

int Flight::heading() const {
    return (int(roundf(angle*57.29578f))+450)%360;
}

Scene::Scene(uint32_t elapsed) : ms(elapsed), phase(float(elapsed%DemoPeriodMs)/DemoPeriodMs) {
    // Scripted demonstration. Positions depend on simulation time, never frame count.
    const char* codes[] = {"ACA452","WJA217","AFR831"};
    const char* phases[] = {"Approach","Holding short","Overflight"};
    const int alt[] = {int(roundf(27*(1-phase)))*100+200,0,8500};
    const int speed[] = {178-int(41*phase),0,265};
    for (int i=0;i<FlightCount;++i) {
        float u=i==1 ? 0.f : phase;
        auto p=trackPosition(i,u);
        auto ahead=trackPosition(i,u+0.001f);
        int x=int(roundf(p.x)),y=int(roundf(p.y));
        Box box;
        if (i==0) box={x>97?77:x-20,y-64,86,35};
        else if (i==1) box={x+23,y+16,86,35};
        else box={x-110,std::max(33,y-43),86,35};
        flights[i]={codes[i],phases[i],p,atan2f(ahead.y-p.y,ahead.x-p.x),alt[i],speed[i],box};
    }
}

int Scene::hit(int x,int y,int selected) const {
    if (x<0 || x>=Width || y<0 || y>=Height) return selected;
    if (y<MapTop) return selected;
    if (y>=MapBottom) {
        if (selected<0) return x/(Width/FlightCount);
        return x>=426 ? -1 : selected;
    }
    int best=-1;
    float distance=21*21;
    for (int i=0;i<FlightCount;++i) {
        float dx=x-flights[i].pos.x,dy=y-flights[i].pos.y;
        if (dx*dx+dy*dy < distance) {best=i;distance=dx*dx+dy*dy;}
    }
    if (best>=0) return best;
    for (int i=0;i<FlightCount;++i)
        if (flights[i].label.contains(x,y,3)) return i;
    return -1;
}
} // namespace atc
