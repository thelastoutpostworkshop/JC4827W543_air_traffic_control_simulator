#pragma once
#include "ShiftTrack.h"
#include "../simulation/Conflict.h"
#include "../audio/Radio.h"

namespace atc {
constexpr uint32_t ShiftMs=180000, FuelAt=75000;
constexpr uint32_t BookingLeadMs=30000;
constexpr int ShiftCount=7, FuelFlight=4, TimetableCount=4;
enum class State { Upcoming, Ready, Queued, Inbound, Cleared, Rolling, Done };
enum class Order { Takeoff, Queue, Land, Hold };

struct Booking {
    const char* code;
    uint32_t contact, target;
    bool departure;
};
constexpr Booking Schedule[ShiftCount]={
    {"WJA217",     0,     0,true},
    {"ACA452",     0, 30000,false},
    {"JBU624", 32000, 62000,false},
    {"POE348", 50000, 80000,true},
    {"UAL385", 50000, 98000,false},
    {"DAL790",100000,130000,false},
    {"AAL785",100000,148000,true}
};

struct ShiftFlight {
    ShiftTrack track;
    State state=State::Upcoming;
    uint32_t due=0,entered=0;
    bool lowFuel=false;
    bool visible() const { return state!=State::Upcoming && state!=State::Done; }
    bool arriving() const { return state==State::Inbound || state==State::Cleared; }
    bool needsOrder() const { return state==State::Ready || state==State::Inbound; }
};

class Shift {
public:
    ShiftFlight flights[ShiftCount];
    Conflict warning;
    uint32_t ms=0,revision=0;
    uint32_t seed=0; // Zero selects the original career timetable.
    int completed=0,conflicts=0,delaySeconds=0;
    int focus=-1,scenario=0;
    void start(radio::Radio& com,int timetable=0,uint32_t trafficSeed=0);
    const Booking& booking(int id) const;
    bool atLake() const { return scenario>=2; }
    const char* runway() const { return atLake()?"12":"07"; }
    uint32_t passWait() const { return passUntil>ms?passUntil-ms:0; }
    bool onFinal(int id) const;
    void advance(uint32_t deltaMs,radio::Radio& com);
    bool issue(int id,Order order,radio::Radio& com);
    bool finished() const { return ms==ShiftMs; }
    int occupant() const;
    int score() const;
    Pose pose(int id,uint32_t ahead=0) const;
    int next(int from) const;
    int strip(int index) const;
    uint32_t slot(int id) const;
    const char* blocked(int id,Order order) const;
    const char* headline() const;
    const char* advice() const;

private:
    enum class Decision { None, Early, FirstArrival, Missed, Fuel, Busy, Hold, Late, LeftWaiting };
    Decision decision=Decision::None;
    int impact=0;
    uint32_t passUntil=0;
    Booking traffic[ShiftCount]{};
    void generateTraffic();
    void note(Decision reason,int cost);
    void events(radio::Radio& com);
    void enter(int id,radio::Radio& com);
    void circle(int id,radio::Radio& com);
    void assess(radio::Radio& com);
};
} // namespace atc
