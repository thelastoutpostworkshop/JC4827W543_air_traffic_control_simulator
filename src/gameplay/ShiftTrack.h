#pragma once
#include "../simulation/Procedure.h"

namespace atc {
// Elapsed time starts when the aircraft appears. Roll starts a fresh clock.
// Sample the present or future. A new holding fix replaces the previous one.
class ShiftTrack {
public:
    void inbound(int id,uint32_t durationMs);
    void waiting();
    void hold(uint32_t elapsedMs);
    void roll(bool departure);
    Pose sample(uint32_t elapsedMs) const;

private:
    Procedure path_,circuit_;
    uint32_t delayMs_=0,startMs_=0,endMs_=0;
    enum class Mode { Waiting, Inbound, Roll };
    Mode mode_=Mode::Waiting;
};
} // namespace atc
