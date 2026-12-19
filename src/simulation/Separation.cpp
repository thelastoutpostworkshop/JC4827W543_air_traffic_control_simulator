#include "Separation.h"
#include <algorithm>
#include <cstdlib>

namespace atc {
namespace {
// Conservative bounds include the end of a hold, descent on final and
// climb after takeoff. A parked aircraft cannot launch without a command.
struct Band { int low, high; };
Band altitudeBand(const Flight& f) {
    if (f.stage==Stage::Takeoff) return {0,MaxAltitude};
    if (f.stage==Stage::Final) return {0,f.altitudeFt};
    if (!f.airborne()) return {};
    if (f.stage==Stage::Holding && f.touchdownMs()) return {0,RushHoldFt};
    return {std::min(f.altitudeFt,f.targetAltitude),
            std::max(f.altitudeFt,f.targetAltitude)};
}
} // namespace

Encounter predictSeparation(const Traffic& traffic) {
    struct Pair { int a,b; };
    Pair pairs[FlightCount*(FlightCount-1)/2];
    int count=0;
    bool active[FlightCount]{};
    for (int i=0;i<FlightCount;++i) {
        const Band a=altitudeBand(traffic.flights[i]);
        if (!a.high) continue;
        for (int j=i+1;j<FlightCount;++j) {
            const Band b=altitudeBand(traffic.flights[j]);
            if (!b.high || b.low-a.high>=SeparationFt || a.low-b.high>=SeparationFt) continue;
            pairs[count++]={i,j};
            active[i]=active[j]=true;
        }
    }
    if (!count) return {};

    Flight future[FlightCount];
    std::copy_n(traffic.flights,FlightCount,future);
    // Even the fastest procedure moves under 1 px per tick. Check every
    // tick whenever either aircraft could close the gap in the next stride.
    constexpr int Stride=10, GuardPx=SeparationPx+2*Stride;
    static_assert(LookaheadMs%StepMs==0);
    for (uint32_t t=0;;) {
        uint32_t dt=std::min(Stride*StepMs,LookaheadMs-t);
        for (int i=0;i<count;++i) {
            const auto [a,b]=pairs[i];
            const Flight& f=future[a];
            const Flight& g=future[b];
            const float dx=f.pos.x-g.pos.x,dy=f.pos.y-g.pos.y;
            const float d2=dx*dx+dy*dy;
            if (d2<GuardPx*GuardPx) dt=StepMs;
            if (d2<SeparationPx*SeparationPx && f.airborne() && g.airborne()
                && std::abs(f.altitudeFt-g.altitudeFt)<SeparationFt) {
                const uint32_t eta=t ? t-traffic.remainderMs_ : 0;
                return {a,b,eta,{(f.pos.x+g.pos.x)*0.5f,(f.pos.y+g.pos.y)*0.5f}};
            }
        }
        if (t==LookaheadMs) return {};
        for (int i=0;i<FlightCount;++i) if (active[i]) future[i].move(dt);
        t+=dt;
    }
}
} // namespace atc
