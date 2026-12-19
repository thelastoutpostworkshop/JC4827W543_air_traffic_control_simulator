#pragma once
#include "../graphics/Canvas.h"

namespace atc {
constexpr int FlightCount=3;
constexpr int MinAltitude=500, MaxAltitude=9500;
constexpr int MinSpeed=120, MaxSpeed=300;
constexpr uint32_t StepMs=25;

struct Flight {
    const char* callsign;
    const char* phase;
    Point pos;
    float angle; // Screen radians clockwise from east
    int altitudeFt, speedKt;
    int targetHeading, targetAltitude, targetSpeed;
    bool returning;
    Point trail[5];
    int trailCount;

    int heading() const { return ((courseQ_+2)/4)%360; }
    bool airborne() const { return altitudeFt>0; }

private:
    friend class Traffic;
    int courseQ_, speedQ_; // Quarter degrees and quarter knots
    int recovery_;
    Point direction_;
    void steer(int courseQ);
    void step();
    void remember();
};

class Traffic {
public:
    Flight flights[FlightCount];
    uint32_t ms;
    Traffic() { reset(); }
    void reset(bool closePair=false);
    void advance(uint32_t elapsedDeltaMs);
    // During automatic turns, keep targetHeading to change speed or altitude.
    bool command(int id,int heading,int altitudeFt,int speedKt);
    // Sample the same dynamics at half-second intervals, starting at +0.5 s.
    static void project(const Flight& f,int heading,Point* output,int count);

private:
    uint32_t remainderMs_;
};
} // namespace atc
