#include "../src/gameplay/Shift.h"
#include "../src/simulation/Airfield.h"
#include <cassert>
#include <cmath>

using namespace atc;

namespace {
void same(Pose a,Pose b) {
    assert(a.pos.x==b.pos.x && a.pos.y==b.pos.y && a.angle==b.angle);
    assert(a.altitudeFt==b.altitudeFt && a.speedKt==b.speedKt);
}

void continuous(const ShiftTrack& track,uint32_t duration,bool lake=false) {
    Pose last=track.sample(0);
    for (uint32_t t=StepMs;t<=duration;t+=StepMs) {
        Pose p=track.sample(t);
        assert(p.pos.x>=(lake?108:19) && p.pos.x<=Width-19);
        assert(p.pos.y>=MapTop+19 && p.pos.y<=MapBottom-19);
        assert(std::hypot(p.pos.x-last.pos.x,p.pos.y-last.pos.y)<1);
        assert(std::abs(p.altitudeFt-last.altitudeFt)<=8 && p.altitudeFt>=0);
        last=p;
    }
}

void testLaps(int id,uint32_t duration,bool lake=false) {
    ShiftTrack direct,landing;
    direct.inbound(id,duration,lake);
    landing=direct;
    landing.roll(false);
    continuous(direct,duration,lake);
    same(direct.sample(duration),landing.sample(0));
    // An airborne hold, a late hold, and a missed landing at the threshold.
    const uint32_t fixes[]={0,duration/2,duration-1250,duration-StepMs,duration};
    for (auto fix:fixes) {
        ShiftTrack delayed=direct;
        delayed.hold(fix);
        same(delayed.sample(fix),direct.sample(fix));
        const auto midway=fix+HoldMs/2;
        Pose turning=delayed.sample(midway);
        assert(turning.altitudeFt>0);
        delayed.hold(midway);
        same(delayed.sample(midway),turning);
        same(delayed.sample(midway+HoldMs),turning);
        continuous(delayed,duration+2*HoldMs,lake);
        for (uint32_t t=fix;t<=duration;t+=StepMs)
            same(delayed.sample(t+2*HoldMs),direct.sample(t));
        // Another clearance after rejoining starts a circuit at the new fix.
        const uint32_t later=(fix+duration)/2;
        delayed.hold(later+2*HoldMs);
        same(delayed.sample(later+3*HoldMs),direct.sample(later));
        same(delayed.sample(duration+3*HoldMs),landing.sample(0));
        delayed.roll(false);
        same(delayed.sample(0),landing.sample(0));
    }
}

void testLake() {
    auto near=[](Point a,Point b) { return std::hypot(a.x-b.x,a.y-b.y)<0.001f; };
    ShiftTrack track;
    track.waiting(true);
    const Pose parked=track.sample(0);
    assert(near(parked.pos,lake::field(-54,14)));
    track.roll(true);
    same(parked,track.sample(0));
    continuous(track,RunwayMs,true);
    assert(near(track.sample(4000).pos,lake::field(-49,0)));
    assert(near(track.sample(RunwayMs).pos,lake::field(88,0)));
    track.roll(false);
    continuous(track,RunwayMs,true);
    assert(near(track.sample(0).pos,lake::Threshold));
    assert(near(track.sample(RunwayMs).pos,lake::field(14,23)));
    assert(!track.onFinal(3000));

    constexpr struct { int id; uint32_t duration; } legs[]={
        {1,12000},{1,13000},{2,30000},{4,48000},{5,24000},{5,28000}
    };
    for (const auto& leg:legs) {
        testLaps(leg.id,leg.duration,true);
        track.inbound(leg.id,leg.duration,true);
        uint32_t gate=0;
        for (uint32_t t=0;t<=leg.duration;t+=StepMs) {
            if (!track.onFinal(t)) { assert(!gate); continue; }
            const auto p=track.sample(t);
            if (!gate) {
                gate=t;
                assert(std::hypot(p.pos.x-lake::Gate.x,p.pos.y-lake::Gate.y)<0.4f);
            }
            const float dx=p.pos.x-lake::Gate.x,dy=p.pos.y-lake::Gate.y;
            assert(std::abs(dx*std::sin(lake::Angle)-dy*std::cos(lake::Angle))<0.001f);
            assert(std::abs(p.angle-lake::Angle)<0.001f);
        }
        assert(gate && gate<leg.duration && !track.onFinal(leg.duration+1));
        track.hold(gate-StepMs);
        assert(!track.onFinal(gate));
        assert(track.onFinal(gate+HoldMs));
    }
}

void checkSpacing(bool early) {
    // Check the reference sequence and recovery timing used by testShift().
    constexpr uint32_t recovery[]={0,30000,137000,50000,98000,155000,115000};
    ShiftTrack tracks[ShiftCount];
    for (uint32_t t=0;t<ShiftMs;t+=StepMs) {
        Pose airborne[ShiftCount];
        int count=0;
        for (int i=0;i<ShiftCount;++i) {
            const Booking& b=Schedule[i];
            const uint32_t enters=early?recovery[i]:b.target;
            if (t<b.contact || t>=enters+RunwayMs) continue;
            auto& track=tracks[i];
            if (t==b.contact) {
                if (b.departure) track.waiting();
                else track.inbound(i,b.target-b.contact);
            }
            if (early && i==2 && t==50000) track.hold(t-b.contact);
            if (early && i==2 && t==53500) {
                track.hold(t-b.contact);
                track.hold(t-b.contact);
            }
            if (early && i==5 && t==100000) track.hold(t-b.contact);
            if (t==enters) track.roll(b.departure);
            const Pose p=track.sample(t-(t<enters?b.contact:enters));
            if (!p.altitudeFt) continue;
            for (int j=0;j<count;++j) {
                const auto& q=airborne[j];
                assert(std::abs(p.altitudeFt-q.altitudeFt)>=SeparationFt ||
                       std::hypot(p.pos.x-q.pos.x,p.pos.y-q.pos.y)>=SeparationPx);
            }
            airborne[count++]=p;
        }
    }
}
} // namespace

void testShiftTrack() {
    ShiftTrack d;
    d.waiting();
    const Pose parked=d.sample(0);
    same(parked,d.sample(48000));
    d.roll(true);
    same(parked,d.sample(0));
    continuous(d,RunwayMs);
    assert(d.sample(RunwayMs).altitudeFt>0);
    d.roll(false);
    continuous(d,RunwayMs);
    assert(d.sample(RunwayMs).speedKt==0);
    for (int i=0;i<ShiftCount;++i)
        if (!Schedule[i].departure) testLaps(i,Schedule[i].target-Schedule[i].contact);
    checkSpacing(false);
    checkSpacing(true);
    testLake();
}
