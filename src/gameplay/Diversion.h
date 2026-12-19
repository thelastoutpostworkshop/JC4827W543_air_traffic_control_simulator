#pragma once
#include "../simulation/Traffic.h"

namespace atc {
// The radar opens with the western cell already approaching the inbound track.
constexpr uint32_t DiversionOffset=82000, JoinLimit=90000;
enum class Outcome { Flying, Storm, Terrain, Separation, Timeout, Parked };

struct Threat {
    Outcome kind=Outcome::Flying;
    int id=-1;
    int seconds=0;
    Point point{};
    bool active() const { return id>=0; }
};

struct Diversion {
    bool captured=false;
    Outcome result=Outcome::Flying;
    int affected=Arrival;
    Threat risk{},preview{};
    const char* blocked=nullptr;
    bool finished() const { return result!=Outcome::Flying; }
    const char* title() const;
    void advance(Traffic& traffic,uint32_t delta);
    void scan(const Traffic& traffic);
    static Threat project(const Flight& flight,int id,int heading,uint32_t ms);
    static Outcome hazard(Point p,int altitude,uint32_t ms);
    static int bayHeading(Point pos);
    const char* checkFinal(const Traffic& traffic) const;

private:
    void check(const Traffic& traffic);
};
} // namespace atc
