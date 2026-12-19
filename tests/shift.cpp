#include "../src/gameplay/Shift.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <random>

using namespace atc;

namespace {
constexpr uint32_t entry[]={0,30000,62000,80000,98000,130000,148000};
constexpr uint32_t duration=180000;

struct Run {
    Shift s;
    radio::Radio com;
    Run() { s.start(com); }
    void until(uint32_t time) {
        assert(time>=s.ms);
        s.advance(time-s.ms,com);
        assert(s.ms==time);
    }
    void order(int id,Order op,bool expected=true) {
        const bool accepted=s.issue(id,op,com);
        assert(accepted==expected);
    }
};

// Check every rendered frame against the independent schedule in PLAN.md.
// The first frame of a new operation may coincide with a runway handoff.
void reference(uint32_t fps,bool queue) {
    Run r;
    const Shift& s=r.s;
    for (uint32_t frame=0;frame<=180*fps;++frame) {
        r.until(frame*1000/fps);
        switch (s.ms) {
            case 0:      r.order(0,Order::Takeoff); break;
            case 5000:   r.order(1,Order::Land); break;
            case 40000:  r.order(2,Order::Land); break;
            case 50000:
                assert(s.warning.active());
                if (queue) r.order(3,Order::Queue);
                break;
            case 75000:  r.order(4,Order::Land); break;
            case 80000:  if (!queue) r.order(3,Order::Takeoff); break;
            case 100000: if (queue) r.order(6,Order::Queue,false); break;
            case 115000: r.order(5,Order::Land); break;
            case 118000: if (queue) r.order(6,Order::Queue); break;
            case 148000: if (!queue) r.order(6,Order::Takeoff); break;
        }
        int busy=-1,completed=0;
        for (int id=0;id<7;++id) {
            const auto& f=s.flights[id];
            const bool done=s.ms>=entry[id]+16000;
            const bool rolling=s.ms>=entry[id] && !done;
            assert((f.state==State::Rolling)==rolling);
            assert((f.state==State::Done)==done);
            if (rolling) busy=id;
            if (done) ++completed;
            if (done || rolling) assert(f.entered==entry[id]);
        }
        if (s.ms<98000) assert(s.flights[4].lowFuel==(s.ms>=75000));
        assert(s.occupant()==busy && s.completed==completed);
        assert(s.delaySeconds==0 && s.conflicts==0 && s.score()==100*completed);
        assert(s.finished()==(s.ms==duration));
    }
    assert(s.completed==7 && s.score()==700 && s.occupant()==-1);
}

void earlyRecovery() {
    Run r;
    const Shift& s=r.s;
    r.order(0,Order::Takeoff);
    r.until(20000);
    r.order(1,Order::Land);
    r.until(40000);
    r.order(2,Order::Land);
    r.until(49999);
    r.order(3,Order::Takeoff,false);
    r.until(50000);
    assert(s.warning.active() && s.conflicts==0);
    r.order(4,Order::Land,false);
    r.order(3,Order::Takeoff);
    assert(s.conflicts==1 && s.occupant()==3);
    assert(s.flights[2].state==State::Inbound && s.flights[2].due==87000);
    assert(s.warning.active() && s.warning.gapMs==11000);
    r.until(53500);
    r.order(2,Order::Hold);
    assert(s.flights[2].due==112000 && s.warning.gapMs==14000);
    r.order(2,Order::Hold);
    assert(s.flights[2].due==137000);
    r.order(2,Order::Land);
    r.until(75000);
    r.order(4,Order::Hold,false);
    r.order(4,Order::Land);
    r.until(100000);
    assert(s.occupant()==4);
    r.order(6,Order::Takeoff,false);
    // Leave a slot for JBU624 by circling DAL790, then launch AAL785
    // between the low-fuel flight and JBU624's delayed touchdown.
    r.order(5,Order::Hold);
    r.order(5,Order::Land);
    r.until(115000);
    r.order(6,Order::Takeoff);
    r.until(171000);
    assert(s.occupant()==-1 && s.completed==7 && s.conflicts==1);
    assert(s.flights[4].entered==98000 && s.flights[2].entered==137000);
    assert(s.flights[5].entered==155000 && s.delaySeconds==100 && s.score()==550);
    r.until(duration);
    assert(std::strstr(s.headline(),"POE348") && std::strstr(s.advice(),"1:20"));
}

void invalidatedSlot() {
    Run r;
    const Shift& s=r.s;
    r.order(0,Order::Takeoff);
    r.until(15000);
    r.order(1,Order::Land);
    r.until(50000);
    r.order(3,Order::Queue);
    assert(s.flights[3].state==State::Queued && s.flights[3].due==80000);
    // The first slot is no longer safe after a manual hold on JBU624.
    r.order(2,Order::Hold);
    r.until(80000);
    assert(s.occupant()==-1 && s.flights[3].state==State::Ready);
    assert(s.conflicts==0 && s.warning.active());
}

void limits() {
    Run r;
    const Shift& s=r.s;
    r.until(8000);
    r.order(0,Order::Takeoff);
    r.order(0,Order::Takeoff,false);
    r.until(24000);
    assert(s.completed==1 && s.delaySeconds==3 && s.score()==97);
    r.order(1,Order::Land);
    r.until(41000);
    r.order(2,Order::Land);
    r.until(75000);
    r.order(4,Order::Land);
    r.until(82000);
    Run late=r;
    late.until(82001);
    late.order(3,Order::Takeoff,false);
    r.order(3,Order::Takeoff);
    r.until(97999);
    assert(s.occupant()==3);
    r.until(98000);
    assert(s.occupant()==4 && s.flights[3].state==State::Done);
    assert(s.conflicts==0);

    // No clearances. The priority flight still needs a protected runway.
    r.s.start(r.com);
    assert(s.ms==0 && s.completed==0 && s.delaySeconds==0 && s.conflicts==0);
    r.until(98000);
    assert(s.occupant()==4 && s.conflicts>0);
    r.s.advance(duration,r.com);
    assert(s.finished() && s.ms==duration && s.completed<7 && s.score()==0);
    const int conflicts=s.conflicts;
    r.order(0,Order::Takeoff,false);
    r.s.advance(1000,r.com);
    assert(s.ms==duration && s.conflicts==conflicts && s.score()==0);
}

void mixedOrders() {
    // Vary commands and frame lengths. Compare complete runway intervals,
    // including handoffs that happened entirely between two samples.
    std::mt19937 rng{23};
    for (int game=0;game<256;++game) {
        Run r;
        Shift& s=r.s;
        while (!s.finished()) {
            const int id=rng()%ShiftCount;
            const auto op=Order(rng()%4);
            r.order(id,op,!s.blocked(id,op));
            s.advance(1+rng()%2100,r.com);
            int busy=-1,completed=0;
            for (int i=0;i<ShiftCount;++i) {
                const auto& f=s.flights[i];
                if (f.state==State::Rolling) {
                    assert(busy==-1 && f.entered<=s.ms && s.ms<f.entered+16000);
                    busy=i;
                } else if (f.state==State::Done) {
                    ++completed;
                    assert(s.ms>=f.entered+16000);
                } else continue;
                for (int j=0;j<i;++j) {
                    const auto& g=s.flights[j];
                    if (g.state==State::Done || g.state==State::Rolling)
                        assert(f.entered>=g.entered+16000 || g.entered>=f.entered+16000);
                }
            }
            assert(s.occupant()==busy && s.completed==completed);
            assert(s.score()==std::max(0,100*completed-s.delaySeconds-50*s.conflicts));
            if (s.ms>=98000) assert(s.flights[4].entered==98000);
        }
    }
}
} // namespace

void testShift() {
    for (uint32_t fps:{15u,30u,60u}) {
        reference(fps,false);
        reference(fps,true);
    }
    earlyRecovery();
    invalidatedSlot();
    limits();
    mixedOrders();
}
