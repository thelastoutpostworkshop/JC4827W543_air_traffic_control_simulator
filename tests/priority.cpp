#include "../src/simulation/Traffic.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <initializer_list>

using namespace atc;

void testPriority() {
    Traffic t;
    t.startMayday();
    const Flight& p=t.flights[Overflight];
    const Flight& d=t.flights[Departure];
    const Flight& a=t.flights[Arrival];
    assert(t.mayday && !t.rush && !t.diversion && !t.priorityCleared && !t.inspecting());
    assert(!std::strcmp(p.callsign,"AFR831") && p.stage==Stage::Final);
    assert(p.heading()==66 && p.altitudeFt==1000 && p.touchdownMs()==18000);
    assert(std::hypot(p.pos.x-83.f,p.pos.y-192.f)<0.5f);
    assert(!t.command(Overflight,90,2000,180));
    assert(!t.clear(Overflight,Clearance::Land));
    assert(!t.clear(Departure,Clearance::Takeoff) && !t.clear(Arrival,Clearance::Land));

    t.advance(2345); // Between ticks. Release must still occur at exactly 46s.
    assert(t.clear(Departure,Clearance::Wait));
    assert(d.remainingMs==46000-2325 && !t.clear(Departure,Clearance::Wait));
    Traffic late=t;
    late.advance(PriorityDeadlineMs-late.ms);
    assert(!late.clear(Overflight,Clearance::Land) && !late.priorityCleared);
    t.advance(PriorityDeadlineMs-1-t.ms);
    const Flight before=p;
    assert(t.clear(Overflight,Clearance::Land) && t.priorityCleared);
    assert(!t.clear(Overflight,Clearance::Land));
    assert(p.pos.x==before.pos.x && p.pos.y==before.pos.y && p.remainingMs==before.remainingMs);

    for (uint32_t tick: {17999u,18000u,33999u,34000u,45999u}) {
        t.advance(tick-t.ms);
        assert(t.occupant()==(tick>=18000 && tick<34000 ? Overflight : -1));
        assert(t.inspecting()==(tick>=34000));
        assert(d.stage==Stage::Waiting && !t.clear(Departure,Clearance::Takeoff));
        assert(!t.clear(Arrival,Clearance::Land));
        if (tick==18000) assert(p.pos.x==188 && p.pos.y==145 && !p.airborne());
    }
    t.advance(1);
    assert(!t.inspecting() && t.occupant()==-1 && d.stage==Stage::Ready);
    assert(!t.clear(Departure,Clearance::Wait));
    Traffic departure=t;
    assert(departure.clear(Departure,Clearance::Takeoff));
    departure.advance(LowFuelMs);
    assert(!departure.flights[Arrival].lowFuel);
    assert(t.clear(Arrival,Clearance::Land));
    t.advance(a.remainingMs+RunwayMs);
    assert(p.stage==Stage::Landed && a.stage==Stage::Landed);
    assert(std::hypot(a.pos.x-p.pos.x,a.pos.y-p.pos.y)>30);
    assert(!t.clear(Arrival,Clearance::Next) && !t.nextCallsign(Arrival));
    t.startDiversion();
    assert(t.diversion && !t.mayday && !t.priorityCleared && !t.inspecting());
}
