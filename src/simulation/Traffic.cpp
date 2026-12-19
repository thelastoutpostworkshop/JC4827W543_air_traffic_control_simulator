#include "Traffic.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
constexpr float DegreesToRadians=0.01745329252f;
constexpr float PixelsPerKnotSecond=0.021f;
constexpr int CircleQ=360*4;
constexpr int TurnQ=3, ReturnTurnQ=4; // 30 and 40 degrees per second
static_assert(StepMs==25,"Update the per-tick rates when changing the time step");

int normalize(int heading) {
    return (heading%360+360)%360;
}

int approach(int current,int target,int amount) {
    return current+std::clamp(target-current,-amount,amount);
}
} // namespace

void Traffic::reset(bool closePair) {
    ms=remainderMs_=0;
    auto place=[&](int id,const char* code,const char* phase,Point pos,int hdg,int alt,int speed) {
        Flight& f=flights[id];
        f=Flight{};
        f.callsign=code;
        f.phase=phase;
        f.pos=pos;
        f.targetHeading=hdg;
        f.steer(hdg*4);
        f.altitudeFt=f.targetAltitude=alt;
        f.speedKt=f.targetSpeed=speed;
        f.speedQ_=speed*4;
    };
    place(1,"WJA217","Holding short",{201,155},305,0,0);
    if (closePair) {
        place(0,"ACA452","Approach",{225,87},90,2000,160);
        place(2,"AFR831","Overflight",{225,107},90,8500,160);
    } else {
        place(0,"ACA452","Approach",{68,174},70,2000,160);
        place(2,"AFR831","Overflight",{320,83},105,8500,260);
    }
}

bool Traffic::command(int id,int heading,int altitudeFt,int speedKt) {
    if (id<0 || id>=FlightCount) return false;
    Flight& f=flights[id];
    heading=normalize(heading);
    if (!f.airborne() || (f.returning && heading!=f.targetHeading)) return false;
    f.targetHeading=heading;
    f.targetAltitude=std::clamp(altitudeFt,MinAltitude,MaxAltitude);
    f.targetSpeed=std::clamp(speedKt,MinSpeed,MaxSpeed);
    return true;
}

void Flight::steer(int courseQ) {
    courseQ_=courseQ;
    angle=(courseQ_*0.25f-90.f)*DegreesToRadians;
    direction_={cosf(angle),sinf(angle)};
}

void Flight::step() {
    int delta=((returning?recovery_:targetHeading)*4-courseQ_+CircleQ)%CircleQ;
    if (delta>CircleQ/2) delta-=CircleQ;
    if (delta) {
        const int turn=returning?ReturnTurnQ:TurnQ;
        steer((courseQ_+std::clamp(delta,-turn,turn)+CircleQ)%CircleQ);
    }
    altitudeFt=approach(altitudeFt,targetAltitude,5); // 200 ft/s
    speedQ_=approach(speedQ_,targetSpeed*4,1);        // 10 kt/s
    speedKt=(speedQ_+2)/4;

    const float distance=speedQ_*(0.25f*PixelsPerKnotSecond*StepMs/1000.f);
    pos.x+=direction_.x*distance;
    pos.y+=direction_.y*distance;

    // Keep practice traffic in view. Even a full turn diameter at 300 kt
    // (18.1 px) leaves 20 px for the selected symbol and brackets.
    constexpr int margin=39;
    const bool outside=pos.x<margin || pos.x>Width-margin ||
                       pos.y<MapTop+margin || pos.y>MapBottom-margin;
    if (outside && !returning) {
        // First turn away from nearby edges, then toward the airport.
        // A direct return can run nearly parallel to an edge for too long.
        const float north=pos.y-(MapTop+MapBottom)*0.5f;
        const float east=Width*0.5f-pos.x;
        const float inward=atan2f(east,north);
        const bool side=fabsf(east)>Width*0.5f-margin-20;
        const bool end=fabsf(north)>(MapBottom-MapTop)*0.5f-margin-20;
        recovery_=north>=0 ? 0 : 180;
        if (side) recovery_=end ? (north>=0?45:135) : 90;
        if (east<0) recovery_=normalize(-recovery_);
        targetHeading=normalize(int(roundf(inward/(DegreesToRadians*5)))*5);
    }
    returning=outside;
}

void Flight::remember() {
    if (trailCount) {
        const float dx=pos.x-trail[0].x,dy=pos.y-trail[0].y;
        if (dx*dx+dy*dy<6*6) return;
    }
    if (trailCount<5) ++trailCount;
    for (int i=trailCount-1;i>0;--i) trail[i]=trail[i-1];
    trail[0]=pos;
}

void Traffic::advance(uint32_t elapsedDeltaMs) {
    ms+=elapsedDeltaMs;
    remainderMs_+=elapsedDeltaMs;
    while (remainderMs_>=StepMs) {
        remainderMs_-=StepMs;
        for (Flight& f : flights) {
            if (!f.airborne()) continue;
            f.remember();
            f.step();
        }
    }
}

void Traffic::project(const Flight& f,int heading,Point* output,int count) {
    Flight forecast=f;
    if (!forecast.returning) forecast.targetHeading=normalize(heading);
    for (int i=0;i<count;++i) {
        if (forecast.airborne()) {
            for (uint32_t t=0;t<500;t+=StepMs) forecast.step();
        }
        output[i]=forecast.pos;
    }
}
} // namespace atc
