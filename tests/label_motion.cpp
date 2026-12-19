#include "../src/input/Controls.h"
#include <cassert>
#include <cmath>

using namespace atc;

namespace {
// Keep the same seven-flight reference sequence as the shift timing tests.
void reference(Controls& ui) {
    auto order=[&](int id,Order request) {
        const bool accepted=ui.shift.issue(id,request,ui.com);
        assert(accepted);
    };
    switch (ui.elapsed()) {
        case 0:      order(0,Order::Takeoff); break;
        case 5000:   order(1,Order::Land); break;
        case 40000:  order(2,Order::Land); break;
        case 50000:  order(3,Order::Queue); break;
        case 75000:  order(4,Order::Land); break;
        case 115000: order(5,Order::Land); break;
        case 118000: order(6,Order::Queue); break;
    }
}

void replay(Drill drill,uint32_t seconds,bool selectArrival=false) {
    Controls ui;
    ui.startDrill(drill);
    if (selectArrival) ui.selected=Arrival;
    const int count=ui.inShift()?ShiftCount:FlightCount;
    const Box* labels=ui.inShift()?ui.shiftLabels:ui.labels;
    const auto position=[&](int id) {
        return ui.inShift()?ui.poses[id].pos:ui.traffic.flights[id].pos;
    };
    Box previous[ShiftCount]{};
    Point lastPos[ShiftCount]{};
    uint32_t lastJump[ShiftCount]{};
    bool warned=false;
    for (uint32_t frame=0;frame<=seconds*30;++frame) {
        const uint32_t ms=frame*1000/30;
        ui.advance(ms-ui.elapsed());
        if (ui.inShift()) reference(ui);
        ui.layout();
        const Conflict& hazard=ui.inShift()?ui.shift.warning:ui.conflict;
        // A newly appearing symbol or conflict marker may need room
        // immediately. Compare the same visible flights between frames.
        bool introduced=hazard.active() && !warned;
        warned=hazard.active();
        for (int i=0;i<count;++i)
            if (labels[i].w && !previous[i].w) introduced=true;
        for (int i=0;i<count;++i) {
            const Box b=labels[i];
            const bool visible=!ui.inShift() || ui.shift.flights[i].visible();
            assert(bool(b.w)==visible);
            if (!visible) {
                previous[i]={};
                continue;
            }
            assert(b.w>0 && b.h>0);
            assert(b.x>=0 && b.x+b.w<=Width && b.y>=MapTop && b.y+b.h<=MapBottom);
            if (hazard.active())
                assert(!b.contains(int(hazard.point.x),int(hazard.point.y),15));
            for (int j=0;j<count;++j) {
                const Box other=labels[j];
                if (!other.w) continue;
                const Point p=position(j);
                assert(!b.contains(int(p.x),int(p.y),20));
                if (j<i) assert(b.x+b.w<other.x || other.x+other.w<b.x ||
                                b.y+b.h<other.y || other.y+other.h<b.y);
            }
            const Point p=position(i);
            const auto old=previous[i];
            // Exclude large taxi repositionings. A change of sides while
            // the aircraft hardly moved must never oscillate frame to frame.
            const double distance=std::hypot(b.x-old.x,b.y-old.y);
            if (!introduced && old.w && std::hypot(p.x-lastPos[i].x,p.y-lastPos[i].y)<2 &&
                distance>12) {
                assert(!lastJump[i] || ms-lastJump[i]>=500);
                lastJump[i]=ms;
                assert(distance<=24);
            }
            previous[i]=b;
            lastPos[i]=p;
        }
        // Hit testing and rendering may ask for layout at the same instant.
        ui.layout();
        for (int i=0;i<count;++i) if (previous[i].w)
            assert(labels[i].x==previous[i].x && labels[i].y==previous[i].y);
    }
}
} // namespace

void testLabelMotion() {
    replay(Drill::Practice,180);
    replay(Drill::Practice,180,true);
    replay(Drill::Crossing,45);
    replay(Drill::Runway,64);
    replay(Drill::Shift,180);
}
