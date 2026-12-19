#pragma once
#include "../graphics/Canvas.h"

namespace atc::lake {
// Runway 12 points southeast. Coordinates are in radar pixels, with
// positive u down the centreline and positive v toward the terminal.
constexpr float Angle=0.5235987756f;
constexpr Point Center{255,133};
constexpr Point field(float u,float v) {
    return {Center.x+0.866025404f*u-0.5f*v,Center.y+0.5f*u+0.866025404f*v};
}
constexpr float FinalLength=56, GateU=-59-FinalLength;
constexpr Point Threshold=field(-59,0), Gate=field(GateU,0);
constexpr Box Badge{int(Gate.x)-38,int(Gate.y)-36,76,20};
} // namespace atc::lake
