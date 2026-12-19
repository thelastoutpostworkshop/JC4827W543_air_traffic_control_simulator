#include "../src/simulation/Traffic.h"
#include <cassert>
#include <cmath>
#include <cstring>

using namespace atc;

namespace {
void issue(Traffic& t,int id,Clearance c,bool expected=true) {
    const char* reason=t.blocked(id,c);
    assert(expected ? !reason : reason && *reason);
    const bool accepted=t.clear(id,c);
    assert(accepted==expected);
}

float distance(Point a,Point b) {
    return std::hypot(a.x-b.x,a.y-b.y);
}

void checkForecast(Traffic t,int id) {
    // The final sample is half a second past the runway handoff.
    const auto& f=t.flights[id];
    Point prediction[33];
    Traffic::project(f,f.targetHeading,prediction,33);
    for (Point p : prediction) {
        t.advance(500);
        assert(distance(f.pos,p)<0.5f);
    }
}

void testWaitAndHold() {
    Traffic t;
    const auto& a=t.flights[Arrival];
    const auto& d=t.flights[Departure];
    const Point start=a.pos,parked=d.pos;
    issue(t,Overflight,Clearance::Land,false);
    issue(t,Departure,Clearance::Wait);
    issue(t,Arrival,Clearance::Hold);
    assert(a.stage==Stage::Holding && a.remainingMs==HoldMs && !a.canVector());
    assert(d.stage==Stage::Waiting && d.remainingMs==WaitMs && t.occupant()==-1);
    const bool vectored=t.command(Arrival,120,5000,180);
    assert(!vectored);
    issue(t,Arrival,Clearance::Land,false);
    t.advance(WaitMs-StepMs);
    issue(t,Departure,Clearance::Takeoff,false);
    t.advance(StepMs);
    assert(d.stage==Stage::Ready && distance(parked,d.pos)==0);
    assert(distance(start,a.pos)>10 && a.altitudeFt==2000);
    issue(t,Departure,Clearance::Takeoff);
    t.advance(HoldMs-WaitMs-StepMs);
    assert(a.stage==Stage::Holding && a.secondsLeft()==1);
    t.advance(StepMs);
    assert(a.stage==Stage::Approach && a.canVector() && distance(start,a.pos)<0.5f);
    assert(a.heading()==70 && t.occupant()==Departure);
    issue(t,Arrival,Clearance::Land,false);
    issue(t,Departure,Clearance::Next,false);
    t.advance(RunwayMs+WaitMs-HoldMs);
    assert(t.occupant()==-1 && d.stage==Stage::Departed && d.airborne() && d.canVector());
    issue(t,Arrival,Clearance::Land);
}

void testLowFuel() {
    Traffic t;
    const auto& a=t.flights[Arrival];
    t.advance(LowFuelMs-1);
    assert(!a.lowFuel);
    Traffic cleared=t;
    issue(cleared,Arrival,Clearance::Land);
    cleared.advance(1);
    assert(!cleared.flights[Arrival].lowFuel);

    issue(t,Arrival,Clearance::Hold);
    t.advance(1);
    assert(a.lowFuel && a.stage==Stage::Holding);
    assert(!t.flights[Departure].lowFuel && !t.flights[Overflight].lowFuel);
    t.advance(a.remainingMs);
    assert(a.lowFuel && a.stage==Stage::Approach);
    issue(t,Arrival,Clearance::Hold,false);
    assert(std::strcmp(t.blocked(Arrival,Clearance::Hold),"Low fuel")==0);
    issue(t,Arrival,Clearance::Land);
    assert(a.lowFuel);
    t.advance(a.remainingMs);
    assert(!a.lowFuel && a.stage==Stage::Landing);

    // A new arrival starts its own timer, even between simulation ticks.
    t.advance(RunwayMs+1);
    issue(t,Arrival,Clearance::Next);
    t.advance(LowFuelMs-1);
    assert(!a.lowFuel);
    t.advance(StepMs);
    assert(a.lowFuel);
}

void testRunwayWindow() {
    Traffic t;
    t.advance(90000); // Start a long final from the far side of the airport.
    issue(t,Arrival,Clearance::Land);
    const auto& a=t.flights[Arrival];
    assert(a.stage==Stage::Final && a.remainingMs>=RunwayMs && !a.canVector());
    t.advance(a.remainingMs-RunwayMs);
    Traffic late=t;
    late.advance(StepMs);
    issue(late,Departure,Clearance::Takeoff,false);
    assert(late.occupant()==-1 && late.flights[Departure].stage==Stage::Ready);

    // With exactly 16 s left, departure and arrival may share a boundary.
    issue(t,Departure,Clearance::Takeoff);
    checkForecast(t,Arrival);
    checkForecast(t,Departure);
    t.advance(RunwayMs-StepMs);
    assert(t.occupant()==Departure && a.stage==Stage::Final);
    t.advance(StepMs);
    assert(t.flights[Departure].stage==Stage::Departed && t.occupant()==Arrival);
    assert(a.stage==Stage::Landing && a.altitudeFt==0 && distance(a.pos,{188,145})<1);
    issue(t,Departure,Clearance::Next);
    issue(t,Arrival,Clearance::Next,false);
    t.advance(RunwayMs-StepMs);
    issue(t,Departure,Clearance::Takeoff,false);
    t.advance(StepMs);
    assert(a.stage==Stage::Landed && a.speedKt==0 && t.occupant()==-1);
    issue(t,Departure,Clearance::Takeoff);
}

void testRunwayReplay() {
    // Advance each run to the same 15 Hz checkpoints in 1, 2 or 4 frames.
    Traffic runs[3];
    Traffic& reference=runs[0];
    for (uint32_t tick=0;tick<80*15;++tick) {
        for (int i=0;i<3;++i) {
            Traffic& t=runs[i];
            if (tick==0) issue(t,Arrival,Clearance::Hold);
            if (tick==15) issue(t,Departure,Clearance::Takeoff);
            if (tick==25*15) issue(t,Arrival,Clearance::Land);
            const uint32_t steps=1u<<i;
            for (uint32_t j=1;j<=steps;++j)
                t.advance((tick*steps+j)*1000/(15*steps)-t.ms);
            assert(t.occupant()==reference.occupant());
            for (int id=0;id<FlightCount;++id) {
                const auto& f=t.flights[id];
                const auto& ref=reference.flights[id];
                assert(f.stage==ref.stage && f.remainingMs==ref.remainingMs);
                assert(f.pos.x==ref.pos.x && f.pos.y==ref.pos.y && f.angle==ref.angle);
                assert(f.altitudeFt==ref.altitudeFt && f.speedKt==ref.speedKt);
                assert(f.pos.x>=12 && f.pos.x<Width-12);
                assert(f.pos.y>=MapTop+12 && f.pos.y<MapBottom-12);
            }
        }
    }
    assert(reference.flights[Arrival].stage==Stage::Landed);
    assert(reference.flights[Departure].stage==Stage::Departed);
    for (int id=Arrival;id<=Departure;++id) {
        const char* next=reference.nextCallsign(id);
        const auto& f=reference.flights[id];
        assert(next && std::strcmp(next,f.callsign)!=0);
        issue(reference,id,Clearance::Next);
        assert(std::strcmp(next,f.callsign)==0);
        assert(f.stage==(id==Arrival?Stage::Approach:Stage::Ready));
        issue(reference,id,Clearance::Next,false);
    }
}
} // namespace

void testRunway() {
    testWaitAndHold();
    testLowFuel();
    testRunwayWindow();
    testRunwayReplay();
}
