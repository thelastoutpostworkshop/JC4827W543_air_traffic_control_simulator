#include "../src/graphics/ShiftLabels.h"
#include "../src/simulation/Airfield.h"
#include <cassert>
#include <cmath>

using namespace atc;

namespace {
bool waiting(const ShiftFlight& f) {
    return f.state==State::Ready || f.state==State::Queued;
}

int check(const Shift& s) {
    Pose p[ShiftCount];
    Box b[ShiftCount];
    layoutShift(s,p,b);
    int visible=0;
    for (int i=0;i<ShiftCount;++i) {
        if (!s.flights[i].visible()) {
            assert(!b[i].w && !b[i].h && !p[i].pos.x && !p[i].pos.y);
            continue;
        }
        ++visible;
        const Box box=b[i];
        assert(box.w==86 && box.h==35);
        assert(box.x>=0 && box.x+box.w<=Width);
        assert(box.y>=MapTop && box.y+box.h<=MapBottom);
        if (s.atLake()) {
            auto b=lake::Badge;
            assert(box.x+box.w<=b.x || box.x>=b.x+b.w || box.y+box.h<=b.y || box.y>=b.y+b.h);
            assert(!box.contains(int(lake::Gate.x),int(lake::Gate.y),9));
        }
        if (s.warning.active()) {
            const Point target=s.warning.point;
            assert(!box.contains(int(target.x),int(target.y),15));
        }
        for (int j=0;j<ShiftCount;++j) {
            if (!s.flights[j].visible()) continue;
            const Point q=p[j].pos;
            assert(!box.contains(int(q.x),int(q.y),20));
            if (j<=i) continue;
            assert(box.x+box.w<=b[j].x || b[j].x+b[j].w<=box.x ||
                   box.y+box.h<=b[j].y || b[j].y+b[j].h<=box.y);
            if (waiting(s.flights[i]) && waiting(s.flights[j]))
                assert(std::hypot(p[i].pos.x-q.x,p[i].pos.y-q.y)>40);
        }
    }
    return visible;
}
} // namespace

void testShiftLabels() {
    Shift s;
    radio::Radio com;
    for (int scenario=2;scenario<=3;++scenario) {
        s.start(com,scenario);
        for (uint32_t ms=0;ms<ShiftMs;ms+=StepMs) {
            s.advance(ms-s.ms,com);
            check(s);
        }
    }
    // Leave all seven aircraft waiting or circling, then clear them normally
    // in a fresh shift. Check every 25 ms, including entry and exit ticks.
    for (int run=0;run<2;++run) {
        s.start(com);
        for (uint32_t ms=0;ms<ShiftMs;ms+=StepMs) {
            s.advance(ms-s.ms,com);
            if (run) {
                switch (ms) {
                    case 0: assert(s.issue(0,Order::Takeoff,com)); break;
                    case 5000: assert(s.issue(1,Order::Land,com)); break;
                    case 40000: assert(s.issue(2,Order::Land,com)); break;
                    case 53000: assert(s.issue(3,Order::Queue,com)); break;
                    case 75000: assert(s.issue(4,Order::Land,com)); break;
                    case 118000: assert(s.issue(6,Order::Queue,com)); break;
                    case 115000: assert(s.issue(5,Order::Land,com)); break;
                }
            }
            const int visible=check(s);
            if (!run && ms==100000) assert(visible==ShiftCount);
            if (run && ms>=164000) assert(!visible);
        }
    }
}
