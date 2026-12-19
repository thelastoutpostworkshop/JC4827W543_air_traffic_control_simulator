#pragma once
#include "Procedure.h"

namespace atc {
class Traffic;
struct Encounter;
constexpr int FlightCount=3;
constexpr int MinAltitude=500, MaxAltitude=9500;
constexpr int MinSpeed=120, MaxSpeed=300;
constexpr int RushHoldFt=3500;
constexpr uint32_t WaitMs=10000, LowFuelMs=75000;
constexpr uint32_t PriorityTouchdownMs=18000, PriorityDeadlineMs=16000;
constexpr uint32_t InspectionMs=12000, ReopenMs=PriorityTouchdownMs+RunwayMs+InspectionMs;
constexpr int Arrival=0, Departure=1, Overflight=2;

enum class Stage { Approach, Ready, Overflight, Holding, Final, Landing, Landed,
                   Waiting, Takeoff, Departed };
enum class Clearance { Hold, Land, Wait, Takeoff, Next };
const char* commandName(Clearance c);

struct Flight {
    const char* callsign;
    Stage stage;
    uint32_t remainingMs;
    Point pos;
    float angle; // Screen radians clockwise from east
    int altitudeFt, speedKt;
    int targetHeading, targetAltitude, targetSpeed;
    bool returning, lowFuel;
    Point trail[5];
    int trailCount;

    int heading() const { return ((courseQ_+2)/4)%360; }
    bool airborne() const { return altitudeFt>0; }
    bool canVector() const {
        return stage==Stage::Approach || stage==Stage::Overflight || stage==Stage::Departed;
    }
    const char* phase() const;
    int secondsLeft() const { return (remainingMs+999)/1000; }
    uint32_t touchdownMs() const;
    float progress() const;

private:
    friend class Traffic;
    friend struct Diversion;
    friend Encounter predictSeparation(const Traffic&);
    int courseQ_, speedQ_; // Quarter degrees and quarter knots
    int recovery_;
    Point direction_;
    Procedure path_;
    uint32_t resumeMs_=0; // Final approach still to fly after a missed approach
    bool spacing_=false, secondStand_=false;
    // Per 25 ms tick, in quarter degrees, feet and quarter knots.
    struct Rates { uint8_t turnQ, verticalFt, speedQ; };
    Rates rates_{3,5,1};
    void setVector(Point position,int heading,int altitude,int speed);
    void rushFinal(bool second);
    void extendHold();
    void sample();
    void steer(int courseQ);
    void step();
    void move(uint32_t dt);
    void follow(Stage s);
    void remember();
};

class Traffic {
public:
    Flight flights[FlightCount];
    uint32_t ms;
    bool rush=false, diversion=false, mayday=false, priorityCleared=false;
    Traffic() { reset(); }
    void reset(bool closePair=false);
    void startCrossing();
    void startRush();
    void startDiversion();
    void startMayday();
    bool inspecting() const {
        return priorityCleared && ms>=PriorityTouchdownMs+RunwayMs && ms<ReopenMs;
    }
    bool needsSpacing() const { return flights[Arrival].spacing_; }
    uint32_t waitDurationMs() const;
    void advance(uint32_t elapsedDeltaMs);
    // During automatic turns, keep targetHeading to change speed or altitude.
    bool command(int id,int heading,int altitudeFt,int speedKt);
    // A null reason means the clearance is available at this simulation tick.
    const char* blocked(int id,Clearance c) const;
    bool clear(int id,Clearance c);
    int occupant() const;
    const char* nextCallsign(int id) const;
    // Sample the same dynamics at half-second intervals, starting at +0.5 s.
    static void project(const Flight& f,int heading,Point* output,int count);

private:
    friend Encounter predictSeparation(const Traffic&);
    void spawn(int id,bool closePair=false);
    int head_[2]{};
    uint32_t remainderMs_;
    uint32_t arrivalSpawnMs_;
};
} // namespace atc
