#include "../src/simulation/Traffic.h"
#include <cassert>
#include <cmath>
#include <cstring>

using namespace atc;

namespace {
void until(Traffic& t,uint32_t time) {
    assert(time>=t.ms);
    t.advance(time-t.ms);
}

void testWait() {
    Traffic t;
    t.startRush();
    const auto& a=t.flights[Arrival];
    const auto& d=t.flights[Departure];
    const auto& p=t.flights[Overflight];
    assert(t.rush && t.ms==0 && !t.needsSpacing());
    assert(!std::strcmp(a.callsign,"JBU624") && a.touchdownMs()==12000);
    assert(!std::strcmp(d.callsign,"POE348") && d.stage==Stage::Ready);
    assert(!std::strcmp(p.callsign,"UAL385") && p.touchdownMs()==48000);
    assert(!t.clear(Arrival,Clearance::Hold));
    until(t,2345);
    assert(t.clear(Departure,Clearance::Wait));
    assert(d.progress()==0 && !t.clear(Departure,Clearance::Takeoff));
    until(t,12000);
    assert(t.occupant()==Arrival && !a.touchdownMs());
    until(t,24999);
    assert(!p.lowFuel);
    until(t,25000);
    assert(p.lowFuel && !t.clear(Overflight,Clearance::Hold));
    until(t,28000);
    assert(t.occupant()==-1 && d.stage==Stage::Waiting);
    until(t,30000);
    assert(t.clear(Departure,Clearance::Takeoff) && t.occupant()==Departure);
    until(t,46000);
    assert(t.occupant()==-1 && d.stage==Stage::Departed);
    until(t,48000);
    assert(t.occupant()==Overflight && !p.lowFuel);
    until(t,64000);
    assert(t.occupant()==-1 && p.stage==Stage::Landed);
    assert(std::hypot(a.pos.x-p.pos.x,a.pos.y-p.pos.y)>30);
    for (int i=0;i<FlightCount;++i)
        assert(!t.nextCallsign(i) && !t.clear(i,Clearance::Next));
}

void testEarly(uint32_t launch,bool intervene) {
    Traffic t;
    t.startRush();
    const auto& a=t.flights[Arrival];
    until(t,launch);
    const Flight original=a;
    assert(t.clear(Departure,Clearance::Takeoff) && t.occupant()==Departure);
    assert(t.needsSpacing() && a.stage==Stage::Holding);
    assert(a.touchdownMs()==37000-launch && a.remainingMs==HoldMs);
    until(t,launch+1234);
    if (intervene) {
        assert(t.clear(Arrival,Clearance::Hold) && !t.needsSpacing());
        assert(!t.clear(Arrival,Clearance::Hold));
    }
    // Compare a projection made before automatic extension with every
    // half-second of the actual holding circuits, rejoin and final.
    Point forecast[174];
    Traffic::project(a,a.targetHeading,forecast,174);
    Traffic replay=t;
    for (Point p : forecast) {
        replay.advance(500);
        const Point actual=replay.flights[Arrival].pos;
        assert(std::hypot(p.x-actual.x,p.y-actual.y)<0.01f);
    }
    until(t,launch+HoldMs-1);
    assert(t.needsSpacing()!=intervene);
    until(t,launch+HoldMs);
    assert(!t.needsSpacing() && a.touchdownMs()==87000-t.ms);
    assert(a.remainingMs==2*HoldMs && !t.clear(Arrival,Clearance::Hold));
    until(t,48000);
    assert(t.occupant()==Overflight && a.stage==Stage::Holding);
    until(t,64000);
    assert(t.occupant()==-1);
    until(t,launch+3*HoldMs);
    assert(a.stage==Stage::Final && a.touchdownMs()==original.touchdownMs());
    assert(a.pos.x==original.pos.x && a.pos.y==original.pos.y);
    assert(a.altitudeFt==original.altitudeFt && !a.lowFuel);
    until(t,87000);
    assert(t.occupant()==Arrival);
    until(t,103000);
    assert(t.occupant()==-1 && a.stage==Stage::Landed);
    t.reset();
    assert(!t.rush && !t.needsSpacing() && !a.touchdownMs());
}

void testLimits() {
    Traffic t;
    t.startRush();
    until(t,12000);
    assert(!t.clear(Departure,Clearance::Takeoff));
    until(t,28000);
    Traffic wait=t;
    assert(wait.clear(Departure,Clearance::Wait));
    assert(wait.flights[Departure].remainingMs==WaitMs);
    until(t,32000);
    Traffic edge=t;
    assert(edge.clear(Departure,Clearance::Takeoff));
    until(edge,48000);
    assert(edge.flights[Departure].stage==Stage::Departed && edge.occupant()==Overflight);
    until(t,32000+StepMs);
    assert(!t.clear(Departure,Clearance::Takeoff));
    until(t,63999);
    assert(!t.clear(Departure,Clearance::Takeoff));
    until(t,64000);
    assert(t.clear(Departure,Clearance::Takeoff));
}
} // namespace

void testRush() {
    testWait();
    testLimits();
    for (uint32_t launch=0;launch<12000;launch+=StepMs)
        testEarly(launch,(launch/StepMs)%2==0);
}
