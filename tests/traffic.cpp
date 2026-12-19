#include "../src/simulation/Traffic.h"
#include <cassert>
#include <cmath>
#include <iterator>

using namespace atc;

namespace {
struct Command {
    uint32_t ms;
    int id, heading, altitude, speed;
};

// Most commands fall between frames. Two can even arrive within one frame.
constexpr Command commands[]={
    {137,0,350,3000,200}, {145,2,240,7500,230}, {4341,0,15,1500,140},
    {9193,2,80,6500,280}, {15351,0,110,4500,180}, {30779,2,300,8000,250},
    {41583,0,180,500,300}, {70205,2,20,9500,120}, {110237,0,65,2000,160}
};

struct Replay {
    Traffic traffic;
    uint32_t now=0;
    const Command* next=commands;

    void frame(uint32_t end) {
        while (next!=std::end(commands) && next->ms<=end) {
            traffic.advance(next->ms-now);
            now=next->ms;
            const bool accepted=traffic.command(next->id,next->heading,next->altitude,next->speed);
            assert(accepted);
            ++next;
        }
        traffic.advance(end-now);
        now=end;
    }
};

void testReplay() {
    Replay at15,at30,at60;
    for (uint32_t tick=1;tick<=180*60;++tick) {
        const uint32_t ms=tick*1000/60;
        at60.frame(ms);
        if (tick%2==0) at30.frame(ms);
        if (tick%4!=0) continue;
        at15.frame(ms);
        for (int i=0;i<FlightCount;++i) {
            const auto& a=at15.traffic.flights[i];
            assert(a.pos.x>=12 && a.pos.x<Width-12);
            assert(a.pos.y>=MapTop+12 && a.pos.y<MapBottom-12);
            for (auto* run : {&at30,&at60}) {
                const auto& b=run->traffic.flights[i];
                assert(a.pos.x==b.pos.x && a.pos.y==b.pos.y && a.angle==b.angle);
                assert(a.altitudeFt==b.altitudeFt && a.speedKt==b.speedKt);
                assert(a.targetHeading==b.targetHeading && a.returning==b.returning);
            }
        }
    }
}
} // namespace

void testTraffic() {
    Traffic traffic;
    const auto& arrival=traffic.flights[0];
    const auto& ground=traffic.flights[1];
    const Point inbound=arrival.pos,parked=ground.pos;
    const bool cleared=traffic.command(1,70,2500,180);
    assert(!cleared);
    traffic.command(0,350,2500,180);
    assert(arrival.heading()==70 && arrival.altitudeFt==2000 && arrival.speedKt==160);
    traffic.advance(500);
    assert(arrival.pos.x>inbound.x && arrival.pos.y<inbound.y);
    assert(arrival.heading()>0 && arrival.heading()<70);
    assert(arrival.altitudeFt>2000 && arrival.altitudeFt<2500);
    assert(arrival.speedKt>160 && arrival.speedKt<180);
    traffic.advance(3500);
    assert(arrival.heading()==350 && arrival.altitudeFt==2500 && arrival.speedKt==180);

    // Turning back through north must take the short arc and follow the preview.
    traffic.command(0,350,2000,160);
    Point route[8];
    Traffic::project(arrival,10,route,8);
    assert(arrival.targetHeading==350);
    traffic.command(0,10,2000,160);
    for (int i=0;i<8;++i) {
        traffic.advance(500);
        if (i==0) {
            assert(arrival.heading()<10);
            assert(arrival.altitudeFt>2000 && arrival.altitudeFt<2500);
            assert(arrival.speedKt>160 && arrival.speedKt<180);
        }
        assert(std::hypot(route[i].x-arrival.pos.x,route[i].y-arrival.pos.y)<0.5f);
    }
    assert(arrival.heading()==10 && arrival.altitudeFt==2000 && arrival.speedKt==160);
    assert(ground.pos.x==parked.x && ground.pos.y==parked.y && ground.speedKt==0 && ground.altitudeFt==0);
    testReplay();
}
