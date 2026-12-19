#pragma once
#include <stdint.h>
#include "../graphics/Canvas.h"

namespace atc {
constexpr uint32_t DemoPeriodMs = 30000;
constexpr int FlightCount = 3;

struct Flight {
    const char* callsign;
    const char* phase;
    Point pos;
    float angle; // radians, clockwise from screen +X
    int altitudeFt, speedKt;
    Box label;
    int heading() const;
};

struct Scene {
    uint32_t ms;
    float phase;
    Flight flights[FlightCount];
    explicit Scene(uint32_t elapsed);
    int hit(int x, int y, int selected) const;
};

Point trackPosition(int id, float phase);
} // namespace atc
