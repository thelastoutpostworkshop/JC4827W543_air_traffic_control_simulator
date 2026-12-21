#include "DrillResult.h"
#include "../simulation/Separation.h"
#include <algorithm>
#include <cstdlib>

namespace atc {
void DrillResult::advance(Traffic& traffic,bool isCrossing,uint32_t deltaMs) {
    // Inspect actual positions at every physics tick. A forecast can disappear
    // after a successful turn, or after aircraft have already passed too close.
    while (deltaMs && !finished()) {
        const uint32_t step=std::min(deltaMs,StepMs-traffic.ms%StepMs);
        const bool spacing=traffic.needsSpacing();
        traffic.advance(step);
        deltaMs-=step;
        if (traffic.ms%StepMs) continue;
        elapsedMs=traffic.ms;
        crossing=isCrossing;
        for (int i=0;i<FlightCount;++i) {
            const Flight& a=traffic.flights[i];
            if (!a.airborne()) continue;
            for (int j=i+1;j<FlightCount;++j) {
                const Flight& b=traffic.flights[j];
                if (!b.airborne() || std::abs(a.altitudeFt-b.altitudeFt)>=SeparationFt) continue;
                const float dx=a.pos.x-b.pos.x,dy=a.pos.y-b.pos.y;
                if (dx*dx+dy*dy<SeparationPx*SeparationPx) {
                    first=a.callsign;
                    second=b.callsign;
                    outcome=DrillOutcome::SeparationLost;
                    return;
                }
            }
        }
        if (crossing) {
            if (elapsedMs>=CrossingLimitMs) outcome=DrillOutcome::Separated;
            continue;
        }

        // A manual Hold removes the warning between ticks. If the tick itself
        // clears it, the simulator had to intervene at the end of the circuit.
        const auto& arrival=traffic.flights[Arrival];
        if (arrival.stage==Stage::Holding) missedApproach=true;
        if (spacing && !traffic.needsSpacing()) {
            outcome=DrillOutcome::AutoHold;
        } else if (arrival.stage==Stage::Landed && traffic.flights[Overflight].stage==Stage::Landed) {
            if (traffic.flights[Departure].stage!=Stage::Departed)
                outcome=DrillOutcome::DepartureMissed;
            else
                outcome=missedApproach?DrillOutcome::Recovered:DrillOutcome::Sequenced;
        }
    }
}

const char* DrillResult::title() const {
    switch (outcome) {
        case DrillOutcome::Separated: return "Safe separation";
        case DrillOutcome::SeparationLost: return "Separation lost";
        case DrillOutcome::Sequenced: return "Runway clear";
        case DrillOutcome::Recovered: return "Spacing restored";
        case DrillOutcome::AutoHold: return "Hold missed";
        case DrillOutcome::DepartureMissed: return "Departure missed";
        default: return "";
    }
}
} // namespace atc
