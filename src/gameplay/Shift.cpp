#include "Shift.h"
#include <algorithm>

namespace atc {
namespace {
using radio::Call;
constexpr uint32_t GraceMs=5000;
uint32_t distanceMs(uint32_t a,uint32_t b) { return a>b?a-b:b-a; }
}

void Shift::start(radio::Radio& com) {
    com.clear();
    for (auto& f:flights) f=ShiftFlight{};
    ms=0;
    warning={};
    completed=conflicts=delaySeconds=impact=0;
    decision=Decision::None;
    focus=0;
    events(com);
    assess(com);
    ++revision;
}

int Shift::score() const {
    return std::max(0,completed*100-delaySeconds-50*conflicts);
}

int Shift::occupant() const {
    for (int i=0;i<ShiftCount;++i)
        if (flights[i].state==State::Rolling) return i;
    return -1;
}

Pose Shift::pose(int id,uint32_t ahead) const {
    const ShiftFlight& f=flights[id];
    const uint32_t start=f.state==State::Rolling?f.entered:Schedule[id].contact;
    return f.track.sample(ms-start+ahead);
}

int Shift::next(int from) const {
    // Cycle pending requests. Booked flights remain selectable on the map.
    for (int n=1;n<=ShiftCount;++n) {
        const int i=(from+n)%ShiftCount;
        if (flights[i].needsOrder()) return i;
    }
    return -1;
}

int Shift::strip(int index) const {
    // Unanswered calls come first, followed by the next scheduled events.
    int ids[ShiftCount],count=0;
    auto key=[&](int id) {
        const auto& f=flights[id];
        if (f.needsOrder()) return f.due;
        return ShiftMs+(f.state==State::Upcoming?Schedule[id].contact:
                        f.state==State::Rolling?f.entered:f.due);
    };
    for (int i=0;i<ShiftCount;++i) {
        if (flights[i].state==State::Done) continue;
        int k=count++;
        while (k>0 && key(ids[k-1])>key(i)) {
            ids[k]=ids[k-1];
            --k;
        }
        ids[k]=i;
    }
    return index>=0 && index<count?ids[index]:-1;
}

uint32_t Shift::slot(int id) const {
    if (id<0 || id>=ShiftCount || flights[id].state!=State::Ready) return 0;
    // Search forward from the timetable. Keep two seconds between a
    // booked launch and the preceding operation if the schedule permits.
    uint32_t at=std::max(ms,Schedule[id].target);
    for (;;) {
        uint32_t nextAt=at;
        for (int i=0;i<ShiftCount;++i) {
            const auto& f=flights[i];
            if (i==id || f.state==State::Done || f.state==State::Ready) continue;
            if (f.state==State::Upcoming && Schedule[i].departure) continue;
            const uint32_t start=f.state==State::Rolling?f.entered:
                                 f.state==State::Upcoming?Schedule[i].target:f.due;
            if (distanceMs(start,at)<RunwayMs)
                nextAt=std::max(nextAt,start+RunwayMs+2000);
        }
        if (nextAt==at) return at>ms && at+RunwayMs<=ShiftMs?at:0;
        at=nextAt;
    }
}

const char* Shift::blocked(int id,Order order) const {
    if (finished() || id<0 || id>=ShiftCount) return "Unavailable";
    const auto& f=flights[id];
    switch (order) {
        case Order::Hold:
            if (id==FuelFlight) return "Priority";
            if (!f.arriving()) return "Not inbound";
            return f.due+HoldMs+RunwayMs>ShiftMs?"Too late":nullptr;
        case Order::Land:
            if (id==FuelFlight && ms<FuelAt) return "Calls at 1:15";
            return f.state==State::Inbound?nullptr:"Cleared";
        case Order::Queue:
            if (f.state==State::Ready && Schedule[id].target>ms+BookingLeadMs)
                return "Opens 1:58";
            return slot(id)?nullptr:"No slot";
        case Order::Takeoff:
            if (f.state!=State::Ready) return "Not ready";
            if (occupant()>=0) return "Runway busy";
            if (ms+RunwayMs>ShiftMs) return "Too late";
            if (ms<Schedule[FuelFlight].target && ms+RunwayMs>Schedule[FuelFlight].target)
                return "Low fuel";
            for (const auto& other:flights)
                if (other.state==State::Queued && other.due<ms+RunwayMs) return "Reserved";
            return nullptr;
    }
    return "Unavailable";
}

void Shift::note(Decision reason,int cost) {
    if (cost>impact) {
        impact=cost;
        decision=reason;
    }
}

void Shift::circle(int id,radio::Radio& com) {
    auto& f=flights[id];
    f.track.hold(ms-Schedule[id].contact);
    f.due+=HoldMs;
    f.state=State::Inbound;
    com.say(Schedule[id].code,Call::Hold);
    focus=id;
    ++revision;
}

void Shift::enter(int id,radio::Radio& com) {
    auto& f=flights[id];
    const bool departure=Schedule[id].departure;
    f.state=State::Rolling;
    f.entered=ms;
    f.lowFuel=false;
    f.track.roll(departure);
    if (departure) com.say(Schedule[id].code,Call::Takeoff);
    ++revision;
}

bool Shift::issue(int id,Order order,radio::Radio& com) {
    if (blocked(id,order)) return false;
    auto& f=flights[id];
    const char* code=Schedule[id].code;
    switch (order) {
        case Order::Queue:
            f.due=slot(id);
            f.state=State::Queued;
            com.say(code,Call::Wait);
            break;
        case Order::Takeoff:
            enter(id,com);
            // A direct launch overrides a non-priority approach. Charge
            // each actual go-around once, never the preceding advisory.
            for (int i=0;i<ShiftCount;++i) {
                if (flights[i].arriving() && flights[i].due<ms+RunwayMs) {
                    note(id==3 && i==2?Decision::Early:Decision::Busy,75);
                    ++conflicts;
                    circle(i,com);
                }
            }
            break;
        case Order::Land:
            f.state=State::Cleared;
            com.say(code,Call::Land);
            break;
        case Order::Hold:
            note(Decision::Hold,25);
            circle(id,com);
            break;
    }
    if (focus==id && !f.needsOrder()) focus=next(id);
    ++revision;
    assess(com);
    return true;
}

void Shift::events(radio::Radio& com) {
    // Process exits first. A touchdown exactly on the last takeoff's
    // release tick is safe, regardless of how the display batches frames.
    for (int i=0;i<ShiftCount;++i) {
        auto& f=flights[i];
        const auto& b=Schedule[i];
        if (f.state!=State::Rolling || ms!=f.entered+RunwayMs) continue;
        f.state=State::Done;
        ++completed;
        const uint32_t limit=b.target+(b.departure?GraceMs:0);
        if (f.entered>limit) {
            const int late=int((f.entered-limit+999)/1000);
            delaySeconds+=late;
            if (b.departure) note(Decision::Late,late);
        }
        com.say(b.code,b.departure?Call::Airborne:Call::Vacated);
        ++revision;
    }
    if (finished()) {
        for (const auto& f:flights)
            if (f.state==State::Ready) note(Decision::LeftWaiting,100);
        focus=-1;
        warning={};
        com.clear();
        ++revision;
        return;
    }
    for (int i=0;i<ShiftCount;++i) {
        auto& f=flights[i];
        const auto& b=Schedule[i];
        if (f.state!=State::Upcoming || b.contact!=ms) continue;
        f.due=b.target;
        if (b.departure) {
            f.track.waiting();
            f.state=State::Ready;
        } else {
            f.track.inbound(i,b.target-b.contact);
            f.state=State::Inbound;
        }
        if (i!=FuelFlight) com.say(b.code,b.departure?Call::Ready:Call::Inbound);
        if (focus<0 || !flights[focus].needsOrder()) focus=i;
        ++revision;
    }
    if (ms==FuelAt) {
        auto& fuel=flights[FuelFlight];
        fuel.lowFuel=true;
        com.say(Schedule[FuelFlight].code,Call::LowFuel);
        if (fuel.needsOrder()) focus=FuelFlight;
        ++revision;
    }
    for (int i=0;i<ShiftCount;++i) {
        auto& f=flights[i];
        if (!f.arriving() || f.due!=ms) continue;
        // The fuel emergency is protected even if the player misses its call.
        if (i==FuelFlight) {
            if (f.state!=State::Cleared) {
                ++conflicts;
                note(Decision::Fuel,50);
                com.say(Schedule[i].code,Call::Land);
            }
        } else if (f.state!=State::Cleared || occupant()>=0 ||
                   (ms<Schedule[FuelFlight].target && ms+RunwayMs>Schedule[FuelFlight].target)) {
            note(f.state==State::Cleared?Decision::Busy:Decision::Missed,75);
            ++conflicts;
            circle(i,com);
            continue;
        }
        enter(i,com);
    }
    // A change to the arrivals can invalidate a booked launch. Return
    // that flight to the controller instead of forcing an automatic conflict.
    for (int i=0;i<ShiftCount;++i) {
        auto& f=flights[i];
        if (f.state!=State::Queued || f.due!=ms) continue;
        f.state=State::Ready;
        bool safe=blocked(i,Order::Takeoff)==nullptr;
        for (const auto& a:flights)
            if (a.arriving() && a.due<ms+RunwayMs) safe=false;
        if (safe) enter(i,com);
        else {
            focus=i;
            com.say(Schedule[i].code,Call::Ready);
            ++revision;
        }
    }
    if (focus<0 || !flights[focus].visible() || flights[focus].state==State::Rolling)
        focus=next(-1);
}

void Shift::assess(radio::Radio& com) {
    Conflict c;
    const int busy=occupant();
    // Find an impending arrival overlap or a short final before departure.
    for (int i=0;i<ShiftCount;++i) {
        const auto& a=flights[i];
        if (!a.arriving()) continue;
        for (int j=0;j<ShiftCount;++j) {
            const auto& b=flights[j];
            if (j>i && b.arriving()) {
                const uint32_t gap=distanceMs(a.due,b.due);
                if (gap<RunwayMs && (c.kind!=Risk::Spacing || gap<c.gapMs))
                    c={Risk::Spacing,i,j,std::min(a.due,b.due)-ms,gap,{242,121}};
            } else if (busy<0 && b.state==State::Ready && a.due<ms+RunwayMs &&
                       (c.kind==Risk::Clear || (c.kind==Risk::Departure && j==focus))) {
                c={Risk::Departure,j,i,a.due-ms,0,{188,145}};
            }
        }
    }
    const bool changed=c.kind!=warning.kind || c.first!=warning.first || c.second!=warning.second;
    if (changed || c.seconds()!=warning.seconds() || c.urgent()!=warning.urgent()) ++revision;
    warning=c;
    com.alert(c.urgent()?radio::Alert::Runway:radio::Alert::None,changed);
}

void Shift::advance(uint32_t deltaMs,radio::Radio& com) {
    if (finished() || !deltaMs) return;
    const uint32_t target=ms+std::min(deltaMs,ShiftMs-ms);
    if (ms/1000!=target/1000) ++revision;
    // A launch may happen between clock seconds. Its occupancy timer
    // changes at that offset, independently of the shift clock.
    const int busy=occupant();
    if (busy>=0) {
        const uint32_t start=flights[busy].entered;
        if ((ms-start)/1000!=(target-start)/1000) ++revision;
    }
    while (ms<target) {
        uint32_t at=ShiftMs;
        if (ms<FuelAt) at=FuelAt;
        for (int i=0;i<ShiftCount;++i) {
            const auto& f=flights[i];
            if (f.state==State::Upcoming) at=std::min(at,Schedule[i].contact);
            if (f.arriving() || f.state==State::Queued) at=std::min(at,f.due);
            if (f.state==State::Rolling) at=std::min(at,f.entered+RunwayMs);
        }
        ms=std::min(target,at);
        if (ms==at) events(com);
        if (!finished()) assess(com);
    }
}

const char* Shift::headline() const {
    switch (decision) {
        case Decision::Early: return "POE348 forced JBU624 to circle";
        case Decision::Missed: return "A pilot missed landing clearance";
        case Decision::Fuel: return "UAL385 made an emergency landing";
        case Decision::Busy: return "Two flights needed the same runway";
        case Decision::Hold: return "Extra circuits cost runway time";
        case Decision::Late: return "A delayed departure cost points";
        case Decision::LeftWaiting: return "A departure never left the apron";
        default: return completed==ShiftCount?"Seven flights on time":"Flights left waiting";
    }
}

const char* Shift::advice() const {
    switch (decision) {
        case Decision::Early: return "At 0:50, queue POE348 for 1:20. Let JBU624 land first.";
        case Decision::Missed: return "Tap Land before the countdown ends to avoid a 25s hold.";
        case Decision::Fuel: return "Clear UAL385 to land before 1:38. It cannot hold.";
        case Decision::Busy: return "Keep 16 seconds between runway entries. Use Queue.";
        case Decision::Hold: return "Each hold adds 25s. Clear the flight to land again.";
        case Decision::Late: return "Launch WJA217 promptly. Queue later departures.";
        case Decision::LeftWaiting: return "Select each ready flight and launch or book it by 2:44.";
        default: return completed==ShiftCount?"You kept runway 07 clear for the low-fuel arrival.":
            "Tap Next to find pilots still waiting for clearance.";
    }
}
} // namespace atc
