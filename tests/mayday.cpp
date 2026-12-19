#include "../src/graphics/Screen.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <vector>

using namespace atc;

namespace {
Action tap(Controls& ui,int x,int y=246) {
    const auto action=ui.sample(true,x,y,ui.elapsed());
    ui.sample(false,x,y,ui.elapsed());
    return action;
}

void deadlines() {
    Controls ui;
    ui.startDrill(Drill::Mayday);
    // A landing request before Hold short cannot authorize AFR831.
    assert(tap(ui,240)==Action::None && !ui.traffic.priorityCleared);
    assert(tap(ui,80)==Action::Cleared);
    ui.advance(15999);
    assert(!ui.diversion.finished() && ui.dispatch(Overflight)==Dispatch::Priority);
    Controls lastChance=ui;
    assert(tap(lastChance,240)==Action::Cleared);
    lastChance.advance(1);
    assert(!lastChance.diversion.finished() && lastChance.traffic.priorityCleared);
    ui.advance(3000);
    assert(ui.elapsed()==16000 && ui.diversion.result==Outcome::PriorityMissed);
    assert(ui.diversion.affected==Overflight && ui.dispatch(Overflight)==Dispatch::None);
    ui.advance(5000);
    assert(ui.elapsed()==16000);

    // Forgetting ACA452 must produce the same impact on live, hidden and forecast WX.
    uint32_t impact=0;
    for (int mode:{0,245,360}) {
        assert(tap(ui,300)==Action::Drill && ui.mayday() && ui.elapsed()==0);
        assert(!ui.traffic.priorityCleared && !ui.diversion.finished());
        assert(tap(ui,80)==Action::Cleared && tap(ui,240)==Action::Cleared);
        if (mode) {
            tap(ui,230,14);
            tap(ui,mode);
            assert(ui.weatherPanel && (mode==245?ui.weatherAhead:!ui.weather));
        }
        assert(ui.weatherTime(ForecastMs)==stormTime(ForecastMs,true));
        ui.advance(30000);
        assert(ui.diversion.result==Outcome::Storm && ui.diversion.affected==Arrival);
        assert(Weather::stormAt(ui.traffic.flights[Arrival].pos,ui.weatherTime()));
        assert(!ui.weatherPanel && !ui.weatherAhead);
        if (mode) assert(ui.elapsed()==impact);
        else impact=ui.elapsed();
    }
}

// Both approaches cross the same small patch of radar. Follow the actual
// drawn and tappable boxes, including when the rescue truck is visible.
void continuity(bool hold) {
    Controls ui;
    ui.startDrill(Drill::Mayday);
    Box previous[FlightCount]{};
    for (uint32_t frame=0;frame<=3600 && !ui.diversion.finished();++frame) {
        const uint32_t at=frame*1000/30;
        ui.advance(at-ui.elapsed());
        if (at==1000) assert(tap(ui,80)==Action::Cleared);
        if (at==2000) assert(tap(ui,240)==Action::Cleared);
        if (at==4000) {
            assert(tap(ui,400)==Action::Issued && ui.bayAssigned);
            assert(tap(ui,400)==Action::None);
        }
        if (hold && at==23000) assert(tap(ui,400)==Action::Cleared);
        if (at==(hold?50000u:48000u)) assert(tap(ui,400)==Action::Cleared);
        ui.layout();
        for (int i=0;i<FlightCount;++i) {
            const Box b=ui.labels[i];
            const int dx=b.x-previous[i].x,dy=b.y-previous[i].y;
            assert(!frame || dx*dx+dy*dy<=24*24);
            for (int j=0;j<i;++j) {
                const Box c=ui.labels[j];
                assert(b.x+b.w<=c.x || c.x+c.w<=b.x || b.y+b.h<=c.y || c.y+c.h<=b.y);
            }
            previous[i]=b;
        }
    }
    assert(ui.diversion.result==Outcome::Parked);
}

void rescue() {
    Controls ui;
    ui.com.muted=true;
    const auto& t=ui.traffic;
    const auto& priority=t.flights[Overflight];
    const auto& arrival=t.flights[Arrival];
    const auto& departure=t.flights[Departure];
    using Pixels=std::vector<Color>;
    Pixels frame(Width*Height),map(Width*Height),panel(Width*Height);
    Pixels full(Width*Height),base(Width*Height);
    Screen display{frame.data(),map.data()},reference{full.data(),base.data()};
    display.begin();
    reference.begin();
    // Compare only the pixels the firmware would transfer against a full repaint.
    auto draw=[&](uint32_t at,int x=-1,int y=246) {
        const uint32_t before=ui.elapsed();
        assert(at>=before);
        const bool bar=ui.advance(at-before);
        const auto action=x<0?Action::None:tap(ui,x,y);
        Controls copy=ui;
        display.paint(ui,before/1000!=ui.elapsed()/1000,bar || x>=0);
        display.changed.visit([&](Box b) {
            for (int row=b.y;row<b.y+b.h;++row) {
                const int start=row*Width+b.x;
                std::copy_n(frame.begin()+start,b.w,panel.begin()+start);
            }
        });
        reference.invalid=true;
        reference.paint(copy);
        assert(panel==full);
        return action;
    };
    draw(0,420,14);
    assert(ui.drillPanel && draw(0,240,190)==Action::Drill);
    assert(ui.mayday() && t.mayday && ui.diverting() && !ui.drillPanel);
    assert(ui.com.active() && ui.com.muted && !std::strcmp(ui.com.callsign(),"AFR831"));
    assert(!std::strcmp(ui.com.caption(),"MAYDAY"));
    cue::Block samples;
    ui.com.render(samples);
    for (auto s:samples) assert(!s.left && !s.right);

    assert(draw(1000,80)==Action::Cleared && departure.stage==Stage::Waiting);
    assert(draw(2000,240)==Action::Cleared && t.priorityCleared);
    assert(draw(4000,400)==Action::Issued && ui.selected==Arrival);
    draw(17999);
    assert(priority.stage==Stage::Final && t.occupant()<0);
    draw(18000);
    assert(priority.stage==Stage::Landing && t.occupant()==Overflight);
    draw(22000);
    assert(ui.diversion.captured && ui.diversion.blocked);
    // A safe orbit can buy time for the inspection. Re-evaluate the same
    // command later when the projected loop would cross the storm.
    Controls hold=ui;
    assert(hold.dispatch(Arrival)==Dispatch::HoldBay && tap(hold,400)==Action::Cleared);
    assert(hold.traffic.flights[Arrival].stage==Stage::Holding);
    hold.advance(HoldMs);
    assert(hold.dispatch(Arrival)==Dispatch::Rejoin && tap(hold,400)==Action::Cleared);
    hold.advance(90000);
    assert(hold.diversion.result==Outcome::Parked);
    draw(30000);
    assert(!ui.diversion.canHold(t) && draw(30000,400)==Action::None);
    assert(arrival.stage==Stage::Approach);
    draw(33999);
    assert(!t.inspecting() && t.occupant()==Overflight);
    draw(34000);
    assert(t.inspecting() && priority.stage==Stage::Landed && t.occupant()<0);
    assert(t.blocked(Arrival,Clearance::Land) && t.blocked(Departure,Clearance::Takeoff));
    assert(draw(34025,80)==Action::None && departure.stage==Stage::Waiting);

    // Isolate the truck at mid-runway. Its beacon changes between two frames
    // within the same countdown second, even with the weather layer off.
    draw(39000,230,14);
    draw(39000,360);
    draw(39000,454);
    assert(!ui.weather && !ui.weatherPanel);
    draw(40000);
    const auto first=panel;
    draw(40100);
    int changes=0;
    for (int y=113;y<=129;++y) for (int x=232;x<=252;++x)
        changes+=first[y*Width+x]!=panel[y*Width+x];
    assert(changes>8);
    draw(45999);
    assert(t.inspecting() && departure.stage==Stage::Waiting && ui.diversion.blocked);
    draw(46000);
    assert(!t.inspecting() && departure.stage==Stage::Ready);
    assert(ui.dispatch(Departure)==Dispatch::Launch);
    assert(ui.dispatch(Arrival)==Dispatch::Rejoin);
    Controls launch=ui;
    assert(tap(launch,80)==Action::Cleared && launch.traffic.occupant()==Departure);
    assert(tap(launch,400)==Action::None && launch.traffic.flights[Arrival].stage==Stage::Approach);
    assert(draw(48000,400)==Action::Cleared && arrival.stage==Stage::Final);
    draw(120000);
    assert(ui.diversion.result==Outcome::Parked && arrival.stage==Stage::Landed);
    const uint32_t finish=ui.elapsed();
    draw(finish+1000);
    assert(ui.elapsed()==finish);
    assert(draw(finish,300)==Action::Drill && ui.mayday() && ui.elapsed()==0);
    assert(!ui.diversion.captured && !t.priorityCleared && !ui.weather && ui.com.muted);
    draw(16000);
    assert(ui.diversion.result==Outcome::PriorityMissed);
    assert(draw(16000,418)==Action::Drill && ui.drill==Drill::Practice);
    assert(!ui.diverting() && !t.mayday && !t.inspecting() && !ui.diversion.finished());
}
} // namespace

void testMayday() {
    deadlines();
    rescue();
    continuity(false);
    continuity(true);
}
