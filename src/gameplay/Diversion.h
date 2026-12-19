#pragma once
#include "../simulation/Traffic.h"

namespace atc {
// The radar opens with the western cell already approaching the inbound track.
constexpr uint32_t DiversionOffset=82000, JoinLimit=90000;
enum class Outcome { Flying, Storm, Terrain, Separation, Timeout, Parked, PriorityMissed };

// A slower front gives the priority aircraft time to land and the runway
// crew time to inspect 07. Live, preview and collision checks share this clock.
inline uint32_t stormTime(uint32_t ms,bool mayday) {
    return DiversionOffset+(mayday?ms/2:ms);
}

struct Threat {
    Outcome kind=Outcome::Flying;
    int id=-1;
    int seconds=0;
    Point point{};
    bool active() const { return id>=0; }
};

struct Diversion {
    bool captured=false,holdSafe=false;
    Outcome result=Outcome::Flying;
    int affected=Arrival;
    Threat risk{},preview{};
    const char* blocked=nullptr;
    bool finished() const { return result!=Outcome::Flying; }
    const char* title() const;
    void advance(Traffic& traffic,uint32_t delta);
    void scan(const Traffic& traffic);
    static Threat project(const Flight& flight,int id,int heading,uint32_t ms,bool mayday=false);
    static Outcome hazard(Point p,int altitude,uint32_t ms,bool mayday=false);
    static int bayHeading(Point pos);
    const char* checkFinal(const Traffic& traffic) const;
    bool canHold(const Traffic& traffic) const;

private:
    void check(const Traffic& traffic);
};
} // namespace atc
