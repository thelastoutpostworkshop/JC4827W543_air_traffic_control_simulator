#include "Diversion.h"
#include "../graphics/Weather.h"
#include "../graphics/DiversionMap.h"
#include "../simulation/Separation.h"
#include <cmath>
#include <algorithm>

namespace atc {
namespace {
bool insideRidge(Point p) {
    // The same clockwise convex outline is used for the terrain overlay.
    Point a=Ridge[sizeof(Ridge)/sizeof(*Ridge)-1];
    for (Point b:Ridge) {
        if ((b.x-a.x)*(p.y-a.y)<(b.y-a.y)*(p.x-a.x)) return false;
        a=b;
    }
    return true;
}

float distance2(Point a,Point b) {
    const float dx=a.x-b.x,dy=a.y-b.y;
    return dx*dx+dy*dy;
}

Outcome routeRisk(const Procedure& path,const Traffic& traffic) {
    const uint32_t start=traffic.ms-traffic.ms%StepMs;
    for (uint32_t dt=StepMs;dt<=path.durationMs;dt+=StepMs) {
        const Pose p=path.sample(dt);
        const auto risk=Diversion::hazard(p.pos,p.altitudeFt,start+dt,traffic.mayday);
        if (risk!=Outcome::Flying) return risk;
    }
    return Outcome::Flying;
}
} // namespace

Outcome Diversion::hazard(Point p,int altitude,uint32_t ms,bool mayday) {
    if (altitude<=0) return Outcome::Flying;
    if (altitude<3000 && insideRidge(p)) return Outcome::Terrain;
    if (Weather::stormAt(p,stormTime(ms,mayday))) return Outcome::Storm;
    return Outcome::Flying;
}

int Diversion::bayHeading(Point p) {
    return (int(roundf(atan2f(Bay.x-p.x,p.y-Bay.y)*11.459156f))*5+360)%360;
}

void Diversion::check(const Traffic& traffic) {
    const auto& a=traffic.flights[Arrival];
    if (traffic.mayday && !traffic.priorityCleared && traffic.ms>=PriorityDeadlineMs) {
        affected=Overflight;
        result=Outcome::PriorityMissed;
        return;
    }
    for (int i=0;i<FlightCount;++i) {
        const Flight& f=traffic.flights[i];
        if (!f.airborne()) continue;
        result=hazard(f.pos,f.altitudeFt,traffic.ms,traffic.mayday);
        if (finished()) {
            affected=i;
            return;
        }
        for (int j=0;j<i;++j) {
            const Flight& other=traffic.flights[j];
            if (other.airborne() && std::abs(f.altitudeFt-other.altitudeFt)<SeparationFt &&
                distance2(f.pos,other.pos)<SeparationPx*SeparationPx) {
                result=Outcome::Separation;
                return;
            }
        }
    }
    if (a.stage==Stage::Approach || a.stage==Stage::Holding) {
        if (distance2(a.pos,Bay)<=BayRadius*BayRadius) captured=true;
        if (traffic.ms>=JoinLimit) result=Outcome::Timeout;
    }
    if (a.stage==Stage::Landed) result=Outcome::Parked;
}

void Diversion::advance(Traffic& traffic,uint32_t delta) {
    // Inspect every physics tick, including when a slow frame spans a cell
    // boundary or passes straight through the capture circle.
    while (delta && !finished()) {
        const uint32_t step=std::min(delta,StepMs-traffic.ms%StepMs);
        traffic.advance(step);
        delta-=step;
        if (traffic.ms%StepMs==0) check(traffic);
    }
}

Threat Diversion::project(const Flight& flight,int id,int heading,uint32_t ms,bool mayday) {
    if (!flight.airborne() && flight.stage!=Stage::Takeoff) return {};
    Flight future=flight;
    if (!future.returning) future.targetHeading=heading;
    const uint32_t remainder=ms%StepMs;
    for (uint32_t dt=StepMs;dt<=20000;dt+=StepMs) {
        future.move(StepMs);
        if (future.stage==Stage::Landing) break;
        const auto kind=hazard(future.pos,future.altitudeFt,ms-remainder+dt,mayday);
        if (kind!=Outcome::Flying)
            return {kind,id,int((dt-remainder+999)/1000),future.pos};
    }
    return {};
}

const char* Diversion::checkFinal(const Traffic& traffic) const {
    if (!captured) return "Reach BAY";
    if (const char* reason=traffic.blocked(Arrival,Clearance::Land)) return reason;
    // Rebuild the actual curved final with the latest heading and altitude.
    const Flight& a=traffic.flights[Arrival];
    Procedure approach;
    approach.approach(a.pos,a.angle,a.altitudeFt,a.speedKt);
    const Outcome risk=routeRisk(approach,traffic);
    if (risk==Outcome::Storm) return "Storm";
    if (risk==Outcome::Terrain) return "Terrain";
    return nullptr;
}

bool Diversion::canHold(const Traffic& traffic) const {
    if (!traffic.mayday || !captured || traffic.ms>=ReopenMs ||
        traffic.blocked(Arrival,Clearance::Hold)) return false;
    const auto& a=traffic.flights[Arrival];
    Procedure hold;
    hold.hold(a.pos,a.angle,a.altitudeFt,a.speedKt);
    return routeRisk(hold,traffic)==Outcome::Flying;
}

void Diversion::scan(const Traffic& traffic) {
    holdSafe=canHold(traffic);
    risk={};
    for (int i=0;i<FlightCount;++i) {
        const auto& f=traffic.flights[i];
        const Threat next=project(f,i,f.targetHeading,traffic.ms,traffic.mayday);
        if (next.active() && (!risk.active() || next.seconds<risk.seconds)) risk=next;
    }
    if (traffic.flights[Arrival].stage==Stage::Approach) blocked=checkFinal(traffic);
}

const char* Diversion::title() const {
    switch (result) {
        case Outcome::PriorityMissed: return "Mayday missed";
        case Outcome::Storm: return "Storm entry";
        case Outcome::Terrain: return "Below ridge limit";
        case Outcome::Separation: return "Separation lost";
        case Outcome::Timeout: return "Time expired";
        case Outcome::Parked: return "Diversion complete";
        default: return captured?"BAY reached":"Fly via BAY";
    }
}
} // namespace atc
