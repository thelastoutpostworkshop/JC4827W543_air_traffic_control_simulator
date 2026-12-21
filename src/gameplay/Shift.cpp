#include "Shift.h"
#include "../simulation/Airfield.h"
#include "../graphics/Weather.h"
#include <algorithm>

namespace atc {
namespace {
using radio::Call;
constexpr uint32_t GraceMs=5000;
uint32_t distanceMs(uint32_t a,uint32_t b) { return a>b?a-b:b-a; }

// Keep flight IDs, radio voices and approach tracks stable across schedules.
// The two times here are initial contact and planned runway entry, in seconds.
constexpr Booking at(int id,uint32_t contact,uint32_t target) {
    return {Schedule[id].code,1000*contact,1000*target,Schedule[id].departure};
}
constexpr Booking variants[TimetableCount-1][ShiftCount]={
    // Port Alder night. Both later departures go before the next arrival.
    {at(0,0,0), at(1,0,26), at(2,36,66), at(3,18,45),
     at(4,48,96), at(5,116,146), at(6,105,125)},
    // Lake Haven day. ACA452 is on short final when WJA217 checks in.
    {at(0,0,30), at(1,0,13), at(2,23,53), at(3,47,72),
     at(4,46,94), at(5,124,152), at(6,108,131)},
    // Lake Haven night. The fuel call leaves eleven seconds to respond.
    {at(0,0,30), at(1,0,12), at(2,20,50), at(3,73,103),
     at(4,38,86), at(5,116,140), at(6,146,157)}
};
}

const Booking& Shift::booking(int id) const {
    if (seed) return traffic[id];
    return scenario?variants[scenario-1][id]:Schedule[id];
}

void Shift::generateTraffic() {
    // Use a local generator so Retry and Watch replay reconstruct the same
    // schedule independently of audio, UI and platform random state.
    uint32_t state=seed+0x9e3779b9u*scenario;
    auto pick=[&](int lo,int hi) {
        state=1664525u*state+1013904223u;
        return lo+int((state>>8)%uint32_t(hi-lo+1));
    };

    // Allocate whole-second slots in runway order. Keep the opening
    // decision specific to the airport, then vary where departures fit.
    // UAL385 is always airborne by its 1:15 call with at least 11 s left.
    const bool early=pick(0,1);
    int second,launch,fuel;
    if (atLake()) {
        traffic[1]=at(1,0,pick(12,13));
        traffic[0]=at(0,0,pick(29,30));
        second=pick(51,55); // First PASS closure ends at 0:31.590.
        if (early) {
            launch=second+pick(17,20);
            fuel=launch+pick(18,21);
        } else {
            fuel=pick(86,94);
            launch=fuel+pick(17,21);
        }
    } else {
        const int first=pick(25,30);
        traffic[0]=at(0,0,0);
        traffic[1]=at(1,0,first);
        if (early) {
            launch=first+pick(17,20);
            second=launch+pick(17,20);
            fuel=second+pick(28,33);
        } else {
            second=first+pick(28,33);
            launch=second+pick(17,20);
            fuel=launch+pick(17,20);
        }
    }
    traffic[2]=at(2,second-30,second);
    traffic[3]=at(3,launch-pick(19,30),launch);
    traffic[FuelFlight]=at(FuelFlight,fuel-48,fuel);

    // Earlier movements finish by 2:11. Leave at least ten seconds after
    // the night pass reopens at 2:08.440 and clear the runway by 2:59.
    int arrival,departure;
    if (pick(0,1)) {
        arrival=pick(139,143);
        departure=arrival+pick(17,20);
    } else {
        departure=pick(132,138);
        arrival=departure+pick(17,21);
    }
    traffic[5]=at(5,arrival-(atLake()?pick(24,28):30),arrival);
    traffic[6]=at(6,departure-pick(19,30),departure);

    // Shuffle only within a pilot's recorded role. The low-fuel call and
    // approach geometry keep their original flight IDs.
    const char* arrivals[]={Schedule[1].code,Schedule[2].code,Schedule[5].code};
    const char* departures[]={Schedule[0].code,Schedule[3].code,Schedule[6].code,"FFT212"};
    for (int i=2;i>0;--i) std::swap(arrivals[i],arrivals[pick(0,i)]);
    for (int i=3;i>0;--i) std::swap(departures[i],departures[pick(0,i)]);
    int a=0,d=0;
    for (int id=0;id<ShiftCount;++id) if (id!=FuelFlight)
        traffic[id].code=traffic[id].departure?departures[d++]:arrivals[a++];
}

void Shift::start(radio::Radio& com,int timetable,uint32_t trafficSeed) {
    scenario=timetable>=0 && timetable<TimetableCount?timetable:0;
    seed=trafficSeed;
    if (seed) generateTraffic();
    com.clear();
    com.lake=atLake();
    passUntil=Weather::passOpens(0,scenario);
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
    const uint32_t start=f.state==State::Rolling?f.entered:booking(id).contact;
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
        return ShiftMs+(f.state==State::Upcoming?booking(id).contact:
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
    uint32_t at=std::max(ms,booking(id).target);
    for (;;) {
        uint32_t nextAt=at;
        for (int i=0;i<ShiftCount;++i) {
            const auto& f=flights[i];
            if (i==id || f.state==State::Done || f.state==State::Ready) continue;
            if (f.state==State::Upcoming && booking(i).departure) continue;
            const uint32_t start=f.state==State::Rolling?f.entered:
                                 f.state==State::Upcoming?booking(i).target:f.due;
            if (distanceMs(start,at)<RunwayMs)
                nextAt=std::max(nextAt,start+RunwayMs+2000);
        }
        if (nextAt==at) return at>ms && at+RunwayMs<=ShiftMs?at:0;
        at=nextAt;
    }
}

bool Shift::onFinal(int id) const {
    return atLake() && id>=0 && id<ShiftCount && flights[id].arriving() &&
           flights[id].track.onFinal(ms-booking(id).contact);
}

const char* Shift::blocked(int id,Order order) const {
    if (finished() || id<0 || id>=ShiftCount) return "Unavailable";
    const auto& f=flights[id];
    switch (order) {
        case Order::Hold:
            if (id==FuelFlight) return "Priority";
            if (!f.arriving()) return "Not inbound";
            if (onFinal(id)) return "On final";
            return f.due+HoldMs+RunwayMs>ShiftMs?"Too late":nullptr;
        case Order::Land:
            if (id==FuelFlight && ms<FuelAt) return "Calls at 1:15";
            if (f.state==State::Inbound && passWait()) return "Pass closed";
            return f.state==State::Inbound?nullptr:"Cleared";
        case Order::Queue:
            if (f.state==State::Ready && booking(id).target>ms+BookingLeadMs)
                return "Too early";
            return slot(id)?nullptr:"No slot";
        case Order::Takeoff:
            if (f.state!=State::Ready) return "Not ready";
            if (occupant()>=0) return "Runway busy";
            if (ms+RunwayMs>ShiftMs) return "Too late";
            if (ms<booking(FuelFlight).target && ms+RunwayMs>booking(FuelFlight).target)
                return "Low fuel";
            // There is no room to order a turn inside the final corridor.
            if (atLake()) for (int i=0;i<ShiftCount;++i)
                if (onFinal(i) && flights[i].due<ms+RunwayMs) return "On final";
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
    f.track.hold(ms-booking(id).contact);
    f.due+=HoldMs;
    f.state=State::Inbound;
    com.say(booking(id).code,Call::Hold);
    focus=id;
    ++revision;
}

void Shift::enter(int id,radio::Radio& com) {
    auto& f=flights[id];
    const bool departure=booking(id).departure;
    f.state=State::Rolling;
    f.entered=ms;
    f.lowFuel=false;
    f.track.roll(departure);
    if (departure) com.say(booking(id).code,Call::Takeoff);
    ++revision;
}

bool Shift::issue(int id,Order order,radio::Radio& com) {
    if (blocked(id,order)) return false;
    auto& f=flights[id];
    const char* code=booking(id).code;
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
                    const bool firstArrival=id==0 && i==1 && booking(0).target>booking(1).target;
                    note(firstArrival?Decision::FirstArrival:
                         id==3 && i==2?Decision::Early:Decision::Busy,75);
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
        const auto& b=booking(i);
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
        const auto& b=booking(i);
        if (f.state!=State::Upcoming || b.contact!=ms) continue;
        f.due=b.target;
        if (b.departure) {
            f.track.waiting(atLake());
            f.state=State::Ready;
        } else {
            f.track.inbound(i,b.target-b.contact,atLake());
            f.state=State::Inbound;
        }
        if (i!=FuelFlight) com.say(b.code,b.departure?Call::Ready:Call::Inbound);
        if (focus<0 || !flights[focus].needsOrder()) focus=i;
        ++revision;
    }
    if (ms==FuelAt) {
        auto& fuel=flights[FuelFlight];
        fuel.lowFuel=true;
        com.say(booking(FuelFlight).code,Call::LowFuel);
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
                com.say(booking(i).code,Call::Land);
            }
        } else if (f.state!=State::Cleared || occupant()>=0 ||
                   (ms<booking(FuelFlight).target && ms+RunwayMs>booking(FuelFlight).target)) {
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
            com.say(booking(i).code,Call::Ready);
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
                    c={Risk::Spacing,i,j,std::min(a.due,b.due)-ms,gap,atLake()?lake::Center:Point{242,121}};
            } else if (busy<0 && b.state==State::Ready && a.due<ms+RunwayMs &&
                       (c.kind==Risk::Clear || (c.kind==Risk::Departure && j==focus))) {
                c={Risk::Departure,j,i,a.due-ms,0,atLake()?lake::Threshold:Point{188,145}};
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
    const uint32_t waitSeconds=(passWait()+999)/1000;
    unsigned committed=0;
    if (atLake()) for (int i=0;i<ShiftCount;++i)
        if (onFinal(i)) committed|=1u<<i;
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
            if (f.state==State::Upcoming) at=std::min(at,booking(i).contact);
            if (f.arriving() || f.state==State::Queued) at=std::min(at,f.due);
            if (f.state==State::Rolling) at=std::min(at,f.entered+RunwayMs);
        }
        ms=std::min(target,at);
        if (ms==at) events(com);
        if (!finished()) assess(com);
    }
    if (atLake()) {
        if (ms>=passUntil) passUntil=Weather::passOpens(ms,scenario);
        if (waitSeconds!=(passWait()+999)/1000) ++revision;
        for (int i=0;i<ShiftCount;++i)
            if (onFinal(i)!=bool(committed&(1u<<i))) ++revision;
    }
}

const char* Shift::headline() const {
    switch (decision) {
        case Decision::Early: return seed?"An early launch forced a go-around":"POE348 forced JBU624 to circle";
        case Decision::FirstArrival: return seed?"The first launch forced a go-around":"WJA217 forced ACA452 to circle";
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
        case Decision::Early: return seed?"Queue the departure to let the arrival land first.":
            scenario?"Queue POE348 on contact to keep JBU624 on time.":
            "At 0:50, queue POE348 for 1:20. Let JBU624 land first.";
        case Decision::FirstArrival: return seed?"Queue at the start. Clear the first arrival to land.":
            "Queue WJA217 at the start. Let ACA452 land first.";
        case Decision::Missed: return "Tap Land before the countdown ends to avoid a 25s hold.";
        case Decision::Fuel: return (seed || scenario)?"Clear UAL385 when it calls at 1:15. It cannot hold.":
            "Clear UAL385 to land before 1:38. It cannot hold.";
        case Decision::Busy: return "Keep 16 seconds between runway entries. Use Queue.";
        case Decision::Hold: return "Each hold adds 25s. Clear the flight to land again.";
        case Decision::Late: return booking(0).target?"Queue each departure as soon as a slot opens.":
            seed?"Launch the first flight promptly. Queue later departures.":
            "Launch WJA217 promptly. Queue later departures.";
        case Decision::LeftWaiting: return "Select each ready flight and launch or book it by 2:44.";
        default: return completed==ShiftCount?(atLake()?"You kept runway 12 clear for the low-fuel arrival.":
            "You kept runway 07 clear for the low-fuel arrival."):
            "Tap Next to find pilots still waiting for clearance.";
    }
}
} // namespace atc
