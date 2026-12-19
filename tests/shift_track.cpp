#include "../src/gameplay/Shift.h"
#include <cassert>
#include <cmath>

using namespace atc;

namespace {
void same(Pose a,Pose b) {
    assert(a.pos.x==b.pos.x && a.pos.y==b.pos.y && a.angle==b.angle);
    assert(a.altitudeFt==b.altitudeFt && a.speedKt==b.speedKt);
}

void continuous(const ShiftTrack& track,uint32_t duration) {
    Pose last=track.sample(0);
    for (uint32_t t=StepMs;t<=duration;t+=StepMs) {
        Pose p=track.sample(t);
        assert(p.pos.x>=19 && p.pos.x<=Width-19);
        assert(p.pos.y>=MapTop+19 && p.pos.y<=MapBottom-19);
        assert(std::hypot(p.pos.x-last.pos.x,p.pos.y-last.pos.y)<1);
        assert(std::abs(p.altitudeFt-last.altitudeFt)<=8 && p.altitudeFt>=0);
        last=p;
    }
}

void testLaps(int id,uint32_t duration) {
    ShiftTrack direct,landing;
    direct.inbound(id,duration);
    landing.roll(false);
    continuous(direct,duration);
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
        continuous(delayed,duration+2*HoldMs);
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
}
