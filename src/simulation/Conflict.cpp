#include "Conflict.h"
#include <algorithm>

namespace atc {
Conflict predictConflict(const Traffic& traffic,const Encounter& air,bool proposeDeparture) {
    Conflict risk;
    if (air.first>=0)
        risk={Risk::Traffic,air.first,air.second,air.etaMs,0,air.point};

    // The runway is occupied for [touchdown, touchdown + RunwayMs).
    // Known bookings can conflict beyond the airborne forecast horizon.
    int first=Arrival,second=Overflight;
    uint32_t a=traffic.flights[first].touchdownMs();
    uint32_t b=traffic.flights[second].touchdownMs();
    if (!a || (b && b<a)) {
        std::swap(a,b);
        std::swap(first,second);
    }
    if (!a) return risk;
    if (b && b-a<RunwayMs && !risk.urgent())
        return {Risk::Spacing,first,second,b,b-a,{242,121}};

    // Ready by itself does not mean cleared. Preview a launch while
    // inspecting it in practice or facing the decision in the runway drill.
    if (proposeDeparture && traffic.flights[Departure].stage==Stage::Ready &&
        traffic.occupant()<0 && a<RunwayMs && (!risk.active() || a<risk.etaMs))
        return {Risk::Departure,Departure,first,a,0,{188,145}};
    return risk;
}
} // namespace atc
