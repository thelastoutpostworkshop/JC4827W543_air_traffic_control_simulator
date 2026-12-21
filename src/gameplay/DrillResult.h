#pragma once
#include "../simulation/Traffic.h"

namespace atc {
constexpr uint32_t CrossingLimitMs=40000;
constexpr Box DrillPractice{14,211,214,50}, DrillRetry{238,211,228,50};

enum class DrillOutcome : uint8_t {
    Flying, Separated, SeparationLost, Sequenced, Recovered, AutoHold, DepartureMissed
};

struct DrillResult {
    DrillOutcome outcome=DrillOutcome::Flying;
    bool crossing=false;
    uint32_t elapsedMs=0;
    const char* first="";
    const char* second="";

    void advance(Traffic& traffic,bool isCrossing,uint32_t deltaMs);
    bool finished() const { return outcome!=DrillOutcome::Flying; }
    bool success() const {
        return outcome==DrillOutcome::Separated || outcome==DrillOutcome::Sequenced ||
               outcome==DrillOutcome::Recovered;
    }
    const char* title() const;

private:
    bool missedApproach=false;
};
} // namespace atc
