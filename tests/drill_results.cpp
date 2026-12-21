#include "../src/graphics/DrillResultView.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <vector>

namespace {
using namespace atc;

void checkScreen(const DrillResult& result) {
    assert(result.finished() && *result.title());
    std::vector<Color> pixels(Width*Height);
    Canvas g(pixels.data());
    drawDrillResult(g,result);
    // There should be clear margins around the complete report, even for
    // the longest advice. Confirm the button hitboxes match their fills.
    for (int y=0;y<Height;++y) for (int x=0;x<Width;++x)
        if (x<10 || x>=Width-10) assert(pixels[y*Width+x]==pixels[0]);
    for (Box b:{DrillPractice,DrillRetry})
        assert(pixels[(b.y+6)*Width+b.x+b.w/2]!=pixels[0]);
}

void crossing() {
    Traffic t;
    DrillResult result;
    t.startCrossing();
    result.advance(t,true,21449);
    assert(!result.finished());
    result.advance(t,true,50000);
    assert(t.ms==21450 && !result.success() && result.outcome==DrillOutcome::SeparationLost);
    assert(!std::strcmp(result.first,"ACA452") && !std::strcmp(result.second,"AFR831"));
    checkScreen(result);
    result.advance(t,true,10000);
    assert(t.ms==21450);

    // A one-tick breach between two regular forecast scans must still fail.
    t.startCrossing();
    result={};
    t.flights[Overflight].pos={194.84f,120.9999f};
    result.advance(t,true,11000);
    assert(t.ms==10100 && result.outcome==DrillOutcome::SeparationLost);

    for (uint32_t fps:{15u,30u,60u}) for (bool turn:{false,true}) {
        t.startCrossing();
        result={};
        result.advance(t,true,11450);
        if (turn) assert(t.command(Arrival,180,3000,200));
        else assert(t.command(Overflight,270,4000,200));
        for (uint32_t frame=1;t.ms<CrossingLimitMs && !result.finished();++frame) {
            const uint32_t at=11450+frame*1000/fps;
            result.advance(t,true,at-t.ms);
        }
        assert(result.success() && result.outcome==DrillOutcome::Separated);
        assert(t.ms==CrossingLimitMs);
    }
    checkScreen(result);
}

void runway() {
    Traffic t;
    DrillResult result;
    for (uint32_t launch:{28000u,30000u,32000u}) {
        t.startRush();
        result={};
        if (launch>=30000) assert(t.clear(Departure,Clearance::Wait));
        result.advance(t,false,launch);
        assert(t.clear(Departure,Clearance::Takeoff));
        result.advance(t,false,63999-launch);
        assert(!result.finished());
        result.advance(t,false,1);
        assert(result.success() && result.outcome==DrillOutcome::Sequenced);
    }
    checkScreen(result);
    t.startRush();
    result={};
    result.advance(t,false,32025);
    assert(!t.clear(Departure,Clearance::Takeoff));
    result.advance(t,false,40000);
    assert(t.ms==64000 && result.outcome==DrillOutcome::DepartureMissed && !result.success());
    checkScreen(result);

    // Hold is still a valid recovery one millisecond before the first
    // circuit ends. Automatic extension on the next tick gets no credit.
    for (uint32_t launch:{0u,2317u,11999u}) {
        t.startRush();
        result={};
        result.advance(t,false,launch);
        assert(t.clear(Departure,Clearance::Takeoff));
        const uint32_t end=launch-launch%StepMs+HoldMs;
        result.advance(t,false,end-launch-1);
        assert(t.needsSpacing() && !result.finished());
        Traffic automatic=t;
        DrillResult missed=result;
        missed.advance(automatic,false,120000);
        assert(automatic.ms==end && missed.outcome==DrillOutcome::AutoHold && !missed.success());
        checkScreen(missed);
        assert(t.clear(Arrival,Clearance::Hold));
        result.advance(t,false,120000);
        assert(t.ms==103000 && result.outcome==DrillOutcome::Recovered && result.success());
        checkScreen(result);
    }
}
} // namespace

void testDrillResults() {
    crossing();
    runway();
}
