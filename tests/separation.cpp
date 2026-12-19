#include "../src/simulation/Separation.h"
#include <cassert>
#include <cmath>

using namespace atc;

namespace {
// Compare with every live tick, including procedure changes and edge turns.
Encounter verify(Traffic replay) {
    const Encounter forecast=predictSeparation(replay);
    const uint32_t start=replay.ms;
    for (;;) {
        for (int a=0;a<FlightCount;++a) for (int b=a+1;b<FlightCount;++b) {
            const Flight& f=replay.flights[a];
            const Flight& g=replay.flights[b];
            if (!f.airborne() || !g.airborne()) continue;
            if (std::abs(f.altitudeFt-g.altitudeFt)>=SeparationFt) continue;
            if (std::hypot(f.pos.x-g.pos.x,f.pos.y-g.pos.y)>=SeparationPx) continue;
            assert(forecast.first==a && forecast.second==b);
            assert(forecast.etaMs==replay.ms-start);
            assert(forecast.point.x==(f.pos.x+g.pos.x)*0.5f);
            assert(forecast.point.y==(f.pos.y+g.pos.y)*0.5f);
            return forecast;
        }
        const uint32_t next=StepMs-replay.ms%StepMs;
        if (replay.ms-start+next>LookaheadMs) break;
        replay.advance(next);
    }
    assert(forecast.first==-1 && forecast.second==-1);
    return forecast;
}
} // namespace

void testSeparation() {
    Traffic t;
    Flight& a=t.flights[Arrival];
    Flight& b=t.flights[Overflight];
    verify(t);
    t.startCrossing();
    const auto crossing=verify(t);
    assert(crossing.first==Arrival && crossing.second==Overflight && crossing.etaMs==21450);
    assert(std::abs(crossing.point.x-216)<0.01f && crossing.point.y==89);
    assert(t.ms==0 && a.pos.x==110 && b.pos.x==322);
    t.advance(crossing.etaMs-1);
    assert(verify(t).etaMs==1);
    t.advance(1);
    assert(verify(t).first==Arrival && predictSeparation(t).etaMs==0);

    // A single tick inside 32 px between two 250 ms samples.
    t.startCrossing();
    b.pos={194.84f,120.9999f};
    assert(verify(t).etaMs==10100);
    t.advance(10100+StepMs);
    assert(verify(t).first==-1);

    t.startCrossing();
    b.pos.x=352.1f;
    assert(verify(t).first==-1);
    t.advance(StepMs);
    assert(verify(t).etaMs==LookaheadMs);

    t.startCrossing();
    t.command(Arrival,90,4000,200);
    assert(verify(t).first==-1);
    t.command(Arrival,180,3000,200);
    assert(verify(t).first==-1);
    t.command(Arrival,95,3500,300);
    const auto faster=verify(t);
    assert(faster.first==Arrival && faster.etaMs<crossing.etaMs);

    // Both limits are exclusive. Equal-time pairs use the lowest indices.
    t.reset(true);
    b.altitudeFt=b.targetAltitude=a.altitudeFt+SeparationFt;
    assert(verify(t).first==-1);
    b.altitudeFt=b.targetAltitude=a.altitudeFt+SeparationFt-1;
    b.pos.y=a.pos.y+SeparationPx;
    assert(verify(t).first==-1);
    b.pos.y-=0.01f;
    t.flights[Departure]=a;
    const auto tie=verify(t);
    assert(tie.first==Arrival && tie.second==Departure && tie.etaMs==0);

    // The same pair counts only from the first airborne takeoff tick.
    t.reset(true);
    a.pos=t.flights[Departure].pos;
    a.altitudeFt=a.targetAltitude=500;
    assert(verify(t).first==-1);
    a.pos={225,110};
    t.clear(Departure,Clearance::Takeoff);
    const auto lift=verify(t);
    assert(lift.second==Departure && lift.etaMs==14000+StepMs);

    t.startCrossing();
    t.clear(Arrival,Clearance::Hold);
    t.advance(17384);
    verify(t);
    t.advance(9000);
    const bool cleared=t.clear(Arrival,Clearance::Land);
    assert(cleared);
    t.command(Overflight,270,500,300);
    verify(t);
    t.advance(23500);
    verify(t);

    // These early launches force a missed approach. The climbing aircraft
    // and the second arrival must stay separated throughout the detour.
    const uint32_t launches[]={0,7550,11975,28000,32000};
    for (uint32_t launch : launches) {
        t.startRush();
        t.advance(launch);
        const bool tookOff=t.clear(Departure,Clearance::Takeoff);
        assert(tookOff);
        while (t.ms<90000) {
            const auto conflict=verify(t);
            assert(conflict.first==-1);
            t.advance(LookaheadMs);
        }
    }
}
