#pragma once
#include "Traffic.h"

namespace atc {
constexpr uint32_t LookaheadMs=25000;
constexpr int SeparationPx=32, SeparationFt=1000;

struct Encounter {
    int first=-1, second=-1; // Flight indices, or -1 when clear
    uint32_t etaMs=0;
    Point point{}; // Midpoint at the first loss of separation
};

// Includes the current tick. Assumes no further controller instructions.
Encounter predictSeparation(const Traffic& traffic);
} // namespace atc
