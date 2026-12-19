#pragma once
#include "../graphics/Canvas.h"

namespace atc {
constexpr uint32_t StepMs=25, RunwayMs=16000, HoldMs=25000;

struct Pose {
    Point pos;
    float angle; // Screen radians clockwise from east
    int altitudeFt, speedKt;
};

// Each manoeuvre consists of up to four tangent lines and circular arcs.
// Sample by elapsed time so a preview and a live flight follow the same track.
class Procedure {
public:
    uint32_t durationMs=0;
    void approach(Point from,float angle,int altitudeFt,int speedKt,bool lake=false);
    void lakeDownwind(uint32_t duration,int altitudeFt,int speedKt);
    void hold(Point from,float angle,int altitudeFt,int speedKt,bool lake=false);
    void landing(bool secondStand=false,bool lake=false);
    void takeoff(bool lake=false);
    bool onFinal(uint32_t tMs) const;
    Pose sample(uint32_t tMs) const;

private:
    enum class Kind : uint8_t { Approach, Hold, Landing, Takeoff };
    struct Leg {
        Point start;
        float angle, length, turn, radius;
    };
    Kind kind_{};
    bool lake_=false;
    Pose initial_{};
    Leg legs_[4]{};
    int count_=0;
    float length_=0;
    void begin(Kind kind,Pose pose,uint32_t duration);
    void add(float length,float turn=0);
    float approachDistance(float t) const;
    Pose along(float distance) const;
};
} // namespace atc
