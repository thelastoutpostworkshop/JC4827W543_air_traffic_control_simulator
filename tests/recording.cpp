#include "../src/gameplay/Recording.h"
#include <cassert>
#include <cstring>
#include <random>

using namespace atc;

namespace {
void compare(const Shift& live,const Shift& replay) {
    assert(live.scenario==replay.scenario && live.ms==replay.ms);
    assert(live.passWait()==replay.passWait());
    assert(live.score()==replay.score() && live.completed==replay.completed);
    assert(live.delaySeconds==replay.delaySeconds && live.conflicts==replay.conflicts);
    assert(!std::strcmp(live.headline(),replay.headline()));
    assert(!std::strcmp(live.advice(),replay.advice()));
    assert(replay.focus<0 || replay.flights[replay.focus].visible());
    for (int i=0;i<ShiftCount;++i) {
        const auto& a=live.flights[i];
        const auto& b=replay.flights[i];
        assert(a.state==b.state && a.due==b.due && a.entered==b.entered && a.lowFuel==b.lowFuel);
        if (!a.visible()) continue;
        const auto p=live.pose(i),q=replay.pose(i);
        assert(p.pos.x==q.pos.x && p.pos.y==q.pos.y && p.angle==q.angle);
        assert(p.altitudeFt==q.altitudeFt && p.speedKt==q.speedKt);
    }
}

void assortedShifts() {
    std::mt19937 rng{41};
    for (int game=0;game<64;++game) {
        Shift live,replay;
        radio::Radio com,speaker;
        Recording tape;
        live.start(com,game%TimetableCount);
        auto playUntil=[&](uint32_t until) {
            while (live.ms<until) {
                const int id=rng()%ShiftCount;
                const Order order=Order(rng()%4);
                if (live.issue(id,order,com)) tape.record(live.ms,id,order);
                live.advance(std::min<uint32_t>(until-live.ms,1+rng()%600),com);
            }
        };
        playUntil(87231);
        const Shift halfway=live;
        live.advance(1,com);
        playUntil(ShiftMs);
        tape.start(replay,speaker,live.scenario);
        tape.advance(replay,speaker,halfway.ms);
        compare(halfway,replay);
        while (!replay.finished()) tape.advance(replay,speaker,773);
        compare(live,replay);
        assert(tape.played==tape.count && !speaker.active() && !speaker.pending());
    }
}
} // namespace

void testRecording() {
    Recording tape;
    Shift s;
    radio::Radio speaker;
    speaker.volume=5;
    s.start(speaker);
    // A late hold at the same millisecond as its clearance must be
    // reproduced in tap order, even when both fit into one playback frame.
    tape.record(0,0,Order::Takeoff);
    tape.record(11223,1,Order::Land);
    tape.record(11223,1,Order::Hold);
    tape.record(11223,1,Order::Land);
    tape.start(s,speaker,0);
    assert(tape.played==1 && s.occupant()==0 && s.ms==0);
    tape.advance(s,speaker,11222);
    assert(tape.played==1 && s.flights[1].state==State::Inbound);
    tape.advance(s,speaker,1);
    assert(tape.played==4 && s.focus==1 && s.flights[1].state==State::Cleared);
    assert(s.flights[1].due==55000 && !speaker.active() && !speaker.pending());
    assert(!speaker.muted && speaker.volume==5);
    tape.start(s,speaker,0);
    assert(tape.played==1 && tape.count==4);
    tape.advance(s,speaker,UINT32_MAX);
    assert(s.finished() && tape.played==4 && s.flights[1].entered==55000);

    tape.clear();
    tape.start(s,speaker,0);
    tape.advance(s,speaker,ShiftMs);
    assert(s.finished() && s.score()==0 && !tape.count && !tape.played);
    for (int i=0;i<Recording::Capacity+10;++i) tape.record(i,1,Order::Land);
    assert(tape.count==Recording::Capacity);
    assortedShifts();
}
