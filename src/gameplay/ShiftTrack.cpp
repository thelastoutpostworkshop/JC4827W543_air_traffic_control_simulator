#include "ShiftTrack.h"
#include <algorithm>

namespace atc {
void ShiftTrack::inbound(int id,uint32_t durationMs,bool lake) {
    lake_=lake;
    mode_=Mode::Inbound;
    delayMs_=startMs_=endMs_=0;
    // The four approaches join the same final from different entry points.
    constexpr float rad=0.01745329252f;
    if (lake_) {
        // Enter from the lake and the valley south of PASS. All four
        // procedures turn right over the water onto the same narrow final.
        switch (id) {
            case 1: path_.approach({120,124},-86*rad,1500,165,true); break;
            case 2: path_.approach({184,185},-166*rad,3000,175,true); break;
            case 4: path_.lakeDownwind(durationMs,4000,190); break;
            default: path_.approach({139,175},-102*rad,2600,170,true); break;
        }
    } else switch (id) {
        case 1: path_.approach({46,152},5*rad,2400,180); break;     // ACA452
        case 2: path_.approach({97,56},100*rad,3000,175); break;   // JBU624
        case 4: path_.approach({300,65},250*rad,4000,190); break;  // UAL385
        default: path_.approach({45,84},35*rad,2600,170); break;   // DAL790
    }
    path_.durationMs=durationMs;
}

void ShiftTrack::waiting(bool lake) {
    lake_=lake;
    mode_=Mode::Waiting;
    path_.takeoff(lake_);
}

void ShiftTrack::roll(bool departure) {
    mode_=Mode::Roll;
    if (departure) path_.takeoff(lake_);
    else path_.landing(false,lake_);
}

void ShiftTrack::hold(uint32_t elapsedMs) {
    if (mode_!=Mode::Inbound) return;
    if (elapsedMs>=endMs_) {
        const Pose p=sample(elapsedMs);
        circuit_.hold(p.pos,p.angle,p.altitudeFt,p.speedKt,lake_);
        startMs_=endMs_=elapsedMs;
    }
    // Reuse the active circuit for additional laps without a mid-turn snap.
    endMs_+=HoldMs;
    delayMs_+=HoldMs;
}

bool ShiftTrack::onFinal(uint32_t elapsedMs) const {
    return lake_ && mode_==Mode::Inbound && elapsedMs>=endMs_ &&
           path_.onFinal(elapsedMs-delayMs_);
}

Pose ShiftTrack::sample(uint32_t elapsedMs) const {
    if (mode_==Mode::Waiting) return path_.sample(0);
    if (mode_==Mode::Roll) return path_.sample(elapsedMs);
    if (elapsedMs>=endMs_) return path_.sample(elapsedMs-delayMs_);
    if (elapsedMs<startMs_) {
        const uint32_t previous=delayMs_-(endMs_-startMs_);
        return path_.sample(elapsedMs-std::min(elapsedMs,previous));
    }
    const uint32_t lap=(elapsedMs-startMs_)%HoldMs;
    Pose p=circuit_.sample(lap);
    // A go-around can start right at the threshold. Climb back into
    // the pattern and descend to the original approach at the fix.
    const int climb=int(std::min(lap,HoldMs-lap)/4);
    p.altitudeFt+=std::min(climb,std::max(0,3500-p.altitudeFt));
    return p;
}
} // namespace atc
