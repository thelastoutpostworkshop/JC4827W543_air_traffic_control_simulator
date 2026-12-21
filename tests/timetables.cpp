#include "../src/gameplay/Shift.h"
#include "../src/gameplay/Recording.h"
#include "../src/simulation/Airfield.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>

using namespace atc;

namespace {
// Runway entries in roster order, independently of which aircraft goes first.
constexpr uint32_t targets[TimetableCount][ShiftCount]={
    { 0,30,62, 80,98,130,148},
    { 0,26,66, 45,96,146,125},
    {30,13,53, 72,94,152,131},
    {30,12,50,103,86,140,157}
};

void perfect(int scenario,uint32_t fps,bool queue,uint32_t seed=0) {
    Shift s;
    radio::Radio com;
    Recording tape;
    s.start(com,scenario,seed);
    assert(s.scenario==scenario && s.seed==seed);
    auto issue=[&](int id,Order order) {
        assert(s.issue(id,order,com));
        tape.record(s.ms,id,order);
    };
    for (uint32_t frame=0;frame<=180*fps;++frame) {
        const uint32_t time=frame*1000/fps;
        s.advance(time-s.ms,com);
        assert(s.ms==time);
        int completed=0,occupied=-1,count=0;
        Pose airborne[ShiftCount];
        for (int i=0;i<ShiftCount;++i) {
            const Booking& b=s.booking(i);
            const auto& f=s.flights[i];
            const uint32_t target=seed?b.target:1000*targets[scenario][i];
            assert(b.target==target && b.departure==Schedule[i].departure);
            if (!seed) assert(!std::strcmp(b.code,Schedule[i].code));
            assert((f.state==State::Upcoming)==(time<b.contact));
            if (b.departure) {
                if (queue && b.target>b.contact) {
                    if (s.ms==std::max(b.contact,b.target-std::min(b.target,BookingLeadMs))) {
                        assert(s.slot(i)==target);
                        issue(i,Order::Queue);
                    } else if (s.ms>=b.contact && s.ms+BookingLeadMs<b.target)
                        assert(s.blocked(i,Order::Queue));
                } else if (s.ms==target) issue(i,Order::Takeoff);
            } else if (s.ms>=((i==FuelFlight?FuelAt:b.contact)+2000) &&
                       f.state==State::Inbound && !s.passWait())
                issue(i,Order::Land);

            if (time>=target) {
                assert(f.entered==target);
                if (time<target+RunwayMs) {
                    assert(occupied<0 && f.state==State::Rolling);
                    occupied=i;
                } else {
                    assert(f.state==State::Done);
                    ++completed;
                }
            }
            if (!f.visible()) continue;
            const auto p=s.pose(i);
            if (!p.altitudeFt) continue;
            for (int j=0;j<count;++j) {
                const auto& q=airborne[j];
                assert(std::abs(p.altitudeFt-q.altitudeFt)>=SeparationFt ||
                       std::hypot(p.pos.x-q.pos.x,p.pos.y-q.pos.y)>=SeparationPx);
            }
            airborne[count++]=p;
        }
        assert(s.completed==completed && s.occupant()==occupied);
        assert(s.score()==completed*100 && !s.delaySeconds && !s.conflicts);
    }
    assert(s.finished() && s.score()==700);
    if (seed) {
        Shift replay;
        tape.start(replay,com,scenario,seed);
        for (uint32_t frame=1;frame<=180*fps;++frame)
            tape.advance(replay,com,frame*1000/fps-replay.ms);
        assert(replay.finished() && replay.score()==700 && tape.played==ShiftCount);
        assert(!com.active() && !com.pending());
        for (int i=0;i<ShiftCount;++i) {
            assert(replay.flights[i].entered==s.flights[i].entered);
            assert(!std::strcmp(replay.booking(i).code,s.booking(i).code));
        }
    }
}

void randomized(int scenario) {
    Shift s,retry;
    radio::Radio com;
    bool launchBefore=false,launchAfter=false,arrivalBefore=false,arrivalAfter=false,frontier=false;
    for (uint32_t seed=1;seed<=256;++seed) {
        s.start(com,scenario,seed);
        retry.start(com,scenario,seed);
        for (int i=0;i<ShiftCount;++i) {
            const auto& b=s.booking(i);
            const auto& copy=retry.booking(i);
            assert(b.contact==copy.contact && b.target==copy.target && !std::strcmp(b.code,copy.code));
            assert(b.contact<=b.target && b.target+RunwayMs<=ShiftMs);
            assert(b.departure==Schedule[i].departure);
            assert(!b.departure || b.target-b.contact<=BookingLeadMs);
            for (int j=0;j<i;++j) {
                const auto& other=s.booking(j);
                assert(std::strcmp(b.code,other.code));
                assert(std::max(b.target,other.target)-std::min(b.target,other.target)>=RunwayMs);
            }
            com.clear();
            com.say(b.code,b.departure?radio::Call::Ready:radio::Call::Inbound);
            assert(com.active() && !std::strcmp(com.callsign(),b.code));
            frontier|=!std::strcmp(b.code,"FFT212");
        }
        const auto& fuel=s.booking(FuelFlight);
        assert(!std::strcmp(fuel.code,"UAL385") && fuel.contact<FuelAt && fuel.target>=FuelAt+11000);
        const auto middle=s.booking(s.atLake()?FuelFlight:2).target;
        launchBefore|=s.booking(3).target<middle;
        launchAfter|=s.booking(3).target>middle;
        arrivalBefore|=s.booking(5).target<s.booking(6).target;
        arrivalAfter|=s.booking(5).target>s.booking(6).target;
    }
    assert(launchBefore && launchAfter && arrivalBefore && arrivalAfter && frontier);
    for (uint32_t fps:{15u,30u,60u}) {
        for (uint32_t i=1;i<=8;++i) {
            perfect(scenario,fps,true,i*0x9e3779b9u);
            perfect(scenario,fps,false,UINT32_MAX-i+1);
        }
    }
    s.start(com,scenario);
    assert(!s.seed);
    for (int i=0;i<ShiftCount;++i)
        assert(s.booking(i).target==1000*targets[scenario][i]);
}

void priority(int scenario) {
    Shift s;
    radio::Radio com;
    s.start(com,scenario);
    const uint32_t fuel=targets[scenario][FuelFlight]*1000;
    s.advance(fuel-RunwayMs,com);
    // A departure can finish on the priority touchdown tick, never later.
    assert(!s.blocked(0,Order::Takeoff));
    s.advance(1,com);
    assert(!std::strcmp(s.blocked(0,Order::Takeoff),"Low fuel"));
    s.advance(fuel-s.ms,com);
    assert(s.occupant()==FuelFlight && s.flights[FuelFlight].entered==fuel);
    s.advance(ShiftMs,com);
    assert(s.finished() && s.score()==0);
}

void mountainPass(int scenario) {
    Shift s;
    radio::Radio com;
    s.start(com,scenario);
    assert(com.lake && !std::strcmp(s.runway(),"12"));
    assert(s.warning.point.x==lake::Threshold.x && s.warning.point.y==lake::Threshold.y);
    assert(!s.onFinal(1) && !s.blocked(1,Order::Hold));
    s.advance(8000,com);
    assert(s.onFinal(1) && s.blocked(1,Order::Hold) && s.blocked(0,Order::Takeoff));
    assert(s.issue(0,Order::Queue,com) && s.issue(1,Order::Land,com));
    s.advance(19889-s.ms,com);
    assert(!s.passWait());
    s.advance(1,com);
    assert(s.passWait()==11700);
    s.advance(31589-s.ms,com);
    assert(s.passWait()==1 && s.occupant()==0);
    assert(!s.issue(2,Order::Land,com) && s.flights[2].state==State::Inbound);
    s.advance(1,com);
    assert(!s.passWait() && s.issue(2,Order::Land,com));
    s.advance(114790-s.ms,com);
    assert(s.passWait()==(scenario==3?13650u:0u));
    s.advance(128439-s.ms,com);
    assert(bool(s.blocked(5,Order::Land))==(scenario==3));
    s.advance(1,com);
    assert(s.issue(5,Order::Land,com));
    s.start(com,0);
    assert(!com.lake && !std::strcmp(s.runway(),"07") && !s.passWait());
    s.advance(25000,com);
    assert(!s.passWait() && !s.onFinal(1) && !s.blocked(1,Order::Hold));
}
} // namespace

void testTimetables() {
    Shift s;
    radio::Radio com;
    for (int scenario=0;scenario<TimetableCount;++scenario) {
        randomized(scenario);
        for (uint32_t fps:{15u,30u,60u}) {
            perfect(scenario,fps,false);
            perfect(scenario,fps,true);
        }
        priority(scenario);
        s.start(com,scenario);
        if (scenario>=2) {
            mountainPass(scenario);
            assert(s.warning.kind==Risk::Departure && s.warning.second==1);
            assert(s.issue(0,Order::Takeoff,com) && s.conflicts==1);
            assert(std::strstr(s.advice(),"Queue WJA217"));
        } else assert(!s.warning.active());
    }
    s.start(com,-1);
    assert(s.scenario==0);
    s.start(com,TimetableCount);
    assert(s.scenario==0);
    s.start(com,2);
    s.start(com);
    assert(s.scenario==0 && s.ms==0 && !s.warning.active());
}
