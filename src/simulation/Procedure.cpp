#include "Procedure.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
constexpr float Pi=3.14159265f, Runway=-24*Pi/180, FinalLength=65;
constexpr float MinTurnWeight=14; // Pixels of travel time per radian
constexpr Point Threshold{188,145};
constexpr float Roll=88, Taxi=8;

Point direction(float a) { return {cosf(a),sinf(a)}; }
Point shift(Point p,Point d,float distance) {
    return {p.x+d.x*distance,p.y+d.y*distance};
}

// Maximum displacement before the point or a disc around it reaches a map edge.
float room(Point p,Point d,float limit,float radius=0) {
    if (d.x>0) limit=std::min(limit,(Width-20-radius-p.x)/d.x);
    if (d.x<0) limit=std::min(limit,(20+radius-p.x)/d.x);
    if (d.y>0) limit=std::min(limit,(MapBottom-20-radius-p.y)/d.y);
    if (d.y<0) limit=std::min(limit,(MapTop+20+radius-p.y)/d.y);
    return std::max(limit,0.f);
}

Point normal(float angle,int side) {
    return {-side*sinf(angle),side*cosf(angle)};
}

// A tangent circle of radius r extends r*(normal +/- 1) from the aircraft.
float turnRadius(Point p,Point n) {
    return std::min(room(p,{n.x+1,n.y+1},22),room(p,{n.x-1,n.y-1},22));
}

float sweep(float delta,int side) {
    float s=fmodf(side*delta,2*Pi);
    if (s<-0.00001f) s+=2*Pi;
    return side*s;
}
} // namespace

void Procedure::begin(Kind kind,Pose pose,uint32_t duration) {
    kind_=kind;
    initial_=pose;
    durationMs=duration;
    count_=0;
    length_=0;
}

void Procedure::add(float length,float turn) {
    if (length<0.0001f) return;
    const Pose start=along(length_);
    // Give tight edge turns enough time to rotate without snapping.
    const float radius=turn==0 ? 0 : length/turn;
    if (kind_==Kind::Approach || kind_==Kind::Hold)
        length=std::max(length,MinTurnWeight*fabsf(turn));
    legs_[count_++]={start.pos,start.angle,length,turn,radius};
    length_+=length;
}

Pose Procedure::along(float distance) const {
    Pose p=initial_;
    for (int i=0;i<count_;++i) {
        const Leg& leg=legs_[i];
        if (distance>leg.length && i+1<count_) {
            distance-=leg.length;
            continue;
        }
        p.angle=leg.angle+leg.turn*(distance/leg.length);
        if (leg.turn==0) p.pos=shift(leg.start,direction(leg.angle),distance);
        else {
            // Integrate the tangent vector over a constant-radius turn.
            const float r=leg.radius;
            p.pos={leg.start.x+r*(sinf(p.angle)-sinf(leg.angle)),
                   leg.start.y+r*(cosf(leg.angle)-cosf(p.angle))};
        }
        break;
    }
    return p;
}

void Procedure::approach(Point from,float angle,int altitudeFt,int speedKt) {
    begin(Kind::Approach,{from,angle,altitudeFt,speedKt},0);
    const Point fix=shift(Threshold,direction(Runway),-FinalLength);
    // Try both turn directions at each end of a common tangent. This also
    // handles a flight already past the threshold or aimed away from it.
    float best=1e6f, entry=0, exit=0, straight=0, radius=0;
    for (int a : {-1,1}) for (int b : {-1,1}) {
        const Point n=normal(angle,a), m=normal(Runway,b);
        float r=std::max(0.25f,std::min(turnRadius(from,n),turnRadius(fix,m)));
        const Point c=shift(from,n,r), d=shift(fix,m,r);
        const float x=d.x-c.x,y=d.y-c.y,offset=(a-b)*r;
        const float line2=x*x+y*y-offset*offset;
        if (line2<0) continue;
        const float line=sqrtf(line2);
        const float tangent=atan2f(y,x)+atan2f(offset,line);
        const float first=sweep(tangent-angle,a), last=sweep(Runway-tangent,b);
        const float cost=line+std::max(r,MinTurnWeight)*(fabsf(first)+fabsf(last))+(22-r)*2;
        if (cost<best) {
            best=cost;
            entry=first;
            exit=last;
            straight=line;
            radius=r;
        }
    }
    add(radius*fabsf(entry),entry);
    add(straight);
    add(radius*fabsf(exit),exit);
    add(FinalLength);
    const int ticks=int(roundf(length_*1000/(7.f*StepMs)));
    durationMs=StepMs*std::clamp(ticks,int(12000/StepMs),int(32000/StepMs));
}

void Procedure::hold(Point from,float angle,int altitudeFt,int speedKt) {
    begin(Kind::Hold,{from,angle,altitudeFt,speedKt},HoldMs);
    // Select the side with room for a full racetrack. Start on either end
    // of a straight leg so even a hold near the boundary stays in view.
    int side=turnRadius(from,normal(angle,1))>=turnRadius(from,normal(angle,-1))?1:-1;
    const Point n=normal(angle,side);
    const float r=std::clamp(turnRadius(from,n),0.25f,16.f);
    const Point center=shift(from,n,r);
    const float front=room(center,direction(angle),30,r);
    const float back=room(center,direction(angle+Pi),30,r);
    const float length=std::max(front,back);
    if (front>back) add(length);
    add(Pi*r,side*Pi);
    add(length);
    add(Pi*r,side*Pi);
    if (front<=back) add(length);
}

void Procedure::landing(bool secondStand) {
    begin(Kind::Landing,{Threshold,Runway,0,135},RunwayMs);
    add(secondStand?Roll-32:Roll);
    add(9*Pi/2,-Pi/2);
    add(14);
}

void Procedure::takeoff() {
    begin(Kind::Takeoff,{{201,155},-145*Pi/180,0,0},RunwayMs);
    // Taxi to the runway and align on its centreline before accelerating.
    add(Taxi);
    add(5*121*Pi/180,121*Pi/180);
    add(137);
}

Pose Procedure::sample(uint32_t tMs) const {
    if (!tMs || !durationMs) return initial_;
    tMs=std::min(tMs,durationMs);
    const float t=float(tMs)/durationMs;
    if (kind_==Kind::Hold)
        return tMs==durationMs ? initial_ : along(length_*t);
    if (kind_==Kind::Approach) {
        if (tMs==durationMs) return {Threshold,Runway,0,135};
        // Travel in proportion to the integral of linearly decreasing speed.
        const int speed=initial_.speedKt;
        Pose p=along(length_*t*(2*speed+(135-speed)*t)/(speed+135));
        p.altitudeFt=std::max(1,int(roundf(initial_.altitudeFt*(1-t))));
        p.speedKt=int(roundf(speed+(135-speed)*t));
        return p;
    }
    if (kind_==Kind::Landing) {
        const float roll=legs_[0].length;
        if (tMs<9000) {
            const float u=tMs/9000.f;
            Pose p=along(roll*u*(1.55f-0.55f*u));
            p.speedKt=int(roundf(135-115*u));
            return p;
        }
        const float u=(tMs-9000)/7000.f;
        Pose p=along(roll+(length_-roll)*u*(1+u-u*u));
        p.speedKt=int(roundf(20*(1-u)));
        return p;
    }
    const float lineup=length_-137;
    if (tMs<4000) {
        const float u=tMs/4000.f;
        Pose p=along(lineup*u*u*(3-2*u));
        p.speedKt=int(roundf(80*u*(1-u)));
        return p;
    }
    const float u=(tMs-4000)/12000.f;
    Pose p=along(lineup+137*u*u);
    p.speedKt=int(roundf(160*u));
    if (tMs>14000) p.altitudeFt=int((tMs-14000)*600/2000);
    return p;
}
} // namespace atc
