#include "../src/simulation/Separation.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <initializer_list>

using namespace atc;

namespace {
// Preview a new heading before issuing it. Compare projected positions
// against live steps through automatic edge returns and altitude changes.
void checkForecast(Traffic live,int id,int heading) {
    constexpr int count=240;
    Point points[count];
    const Flight& f=live.flights[id];
    const int before=f.targetHeading;
    Traffic::project(f,heading,points,count);
    assert(f.targetHeading==before);
    const bool accepted=live.command(id,heading,f.targetAltitude,f.targetSpeed);
    assert(accepted);
    bool recovered=false;
    for (int i=0;i<count;++i) {
        live.advance(137);
        live.advance(363);
        const Point p=points[i];
        assert(p.x==f.pos.x && p.y==f.pos.y);
        assert(p.x>=20 && p.x<=Width-20);
        assert(p.y>=MapTop+20 && p.y<=MapBottom-20);
        recovered|=f.returning;
    }
    assert(recovered);
}

void checkSeparation() {
    Traffic t;
    t.startDiversion();
    t.advance(24017); // Between ticks, with the aircraft closing head-on.
    assert(predictSeparation(t).first<0);
    t.command(Overflight,270,2000,300);
    const Encounter predicted=predictSeparation(t);
    assert(predicted.first==Arrival && predicted.second==Overflight && predicted.etaMs>0);
    const Flight& a=t.flights[Arrival];
    const Flight& b=t.flights[Overflight];
    auto clear=[&]() {
        return std::abs(a.altitudeFt-b.altitudeFt)>=SeparationFt ||
               std::hypot(a.pos.x-b.pos.x,a.pos.y-b.pos.y)>=SeparationPx;
    };
    t.advance(predicted.etaMs-1);
    assert(clear());
    t.advance(1);
    assert(!clear());
    assert(predicted.point.x==(a.pos.x+b.pos.x)*0.5f);
    assert(predicted.point.y==(a.pos.y+b.pos.y)*0.5f);
}
} // namespace

void testPerformance() {
    Traffic t;
    t.startRush();
    t.startDiversion();
    assert(t.diversion && !t.rush && !t.ms);
    const Flight& a=t.flights[Arrival];
    const Flight& b=t.flights[Overflight];
    const Flight& d=t.flights[Departure];
    assert(!std::strcmp(a.callsign,"ACA452") && a.stage==Stage::Approach);
    assert(!std::strcmp(b.callsign,"AFR831") && b.stage==Stage::Overflight);
    assert(!std::strcmp(d.callsign,"WJA217") && d.stage==Stage::Ready);
    assert(a.pos.x==45 && a.pos.y==109 && a.heading()==90 && a.altitudeFt==2000 && a.speedKt==160);
    assert(b.pos.x==411 && b.pos.y==92 && b.heading()==270 && b.altitudeFt==3500 && b.speedKt==230);
    t.command(Arrival,180,5000,300);
    t.command(Overflight,180,2000,300);
    t.advance(1000);
    assert(a.heading()==120 && a.altitudeFt==2200 && a.speedKt==180);
    assert(b.heading()==250 && b.altitudeFt==3380 && b.speedKt==240);
    checkForecast(t,Arrival,90);
    checkForecast(t,Overflight,270);
    checkSeparation();

    t.advance(LowFuelMs);
    assert(!a.lowFuel && !b.lowFuel);
    t.clear(Departure,Clearance::Takeoff);
    t.advance(RunwayMs);
    assert(d.stage==Stage::Departed);
    t.clear(Arrival,Clearance::Land);
    t.advance(a.remainingMs+RunwayMs);
    assert(a.stage==Stage::Landed);
    for (int id : {Arrival,Departure}) {
        assert(!t.nextCallsign(id) && t.blocked(id,Clearance::Next));
        assert(!t.clear(id,Clearance::Next));
    }

    // Restarting a normal drill restores the same rates for both flights.
    t.startCrossing();
    assert(!t.diversion && t.nextCallsign(Arrival));
    t.command(Arrival,180,5000,300);
    t.command(Overflight,180,2000,300);
    t.advance(1000);
    assert(a.heading()==120 && a.altitudeFt==3200 && a.speedKt==210);
    assert(b.heading()==240 && b.altitudeFt==2800 && b.speedKt==210);
    t.advance(LowFuelMs-1000);
    assert(a.lowFuel);
}
