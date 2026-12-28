#include "../src/hardware/ResistiveTouch.h"
#include "../src/input/Controls.h"
#include <cassert>
#include <cstdio>

using namespace atc;

namespace {
using Resistive::Pair;

// Synthetic XPT2046 readings for the JC4827W543R in landscape orientation.
Pair raw(int x,int y) {
    return {int16_t(3880-y*3625/271),int16_t(3775-x*3475/479)};
}

void testCalibration() {
    Resistive::Calibration cal;
    const Pair tl=cal.map({4000,4000}), br=cal.map({100,100});
    assert(tl.x==0 && tl.y==0 && br.x==479 && br.y==271);

    Resistive::Calibration invalid;
    invalid.right=invalid.left;
    assert(!invalid.valid());
    invalid=cal;
    invalid.swapped=2;
    assert(!invalid.valid());

    // Swap axes and reverse either direction independently.
    for (int flags=0;flags<8;++flags) {
        auto reading=[flags](Pair pixel) {
            Pair p=raw(pixel.x,pixel.y);
            if (flags&1) p.x=4095-p.x;
            if (flags&2) p.y=4095-p.y;
            return flags&4 ? Pair{p.y,p.x} : p;
        };
        Pair corners[4];
        for (int i=0;i<4;++i) corners[i]=reading(Resistive::Targets[i]);
        assert(cal.fit(corners));
        assert(cal.valid());
        corners[2]=corners[0];
        assert(!cal.fit(corners)); // A repeated target must preserve the good fit.
        for (Pair target:Resistive::Targets) {
            const Pair hit=cal.map(reading(target));
            assert(Resistive::delta(hit.x,target.x)<=1);
            assert(Resistive::delta(hit.y,target.y)<=1);
        }
    }
}
} // namespace

void testResistiveTouch() {
    testCalibration();
    Controls ui;
    Resistive::Contact pen;
    const Resistive::Calibration cal;
    uint32_t now=0;
    int issued=0;
    auto poll=[&](Pair p={},int pressure=0) {
        now+=5;
        const bool down=pen.sample(p,pressure);
        const Pair hit=cal.map(pen.point);
        const Action action=ui.sample(down,hit.x,hit.y,now);
        if (action==Action::Issued) ++issued;
    };
    auto hold=[&](int x,int y) {
        for (int i=0;i<3;++i) poll(raw(x,y),800);
    };
    auto tap=[&](Box b) {
        hold(b.x+b.w/2,b.y+b.h/2);
        poll();
        poll();
    };

    ui.home(true);
    const Pair start=raw(StartHome.x+30,StartHome.y+20);
    poll(start,100);
    poll(start,100);
    poll(start,800);
    poll();
    assert(ui.page==Page::Home && ui.homeMs==0);
    tap(AboutHome);
    assert(ui.page==Page::About && ui.homeMs==IntroMs);
    tap(AboutHelp);
    assert(ui.page==Page::Help);
    tap({369,154,2,2}); // The QR code is for scanning only.
    assert(ui.page==Page::Help);
    tap(AboutBack);
    assert(ui.page==Page::About);
    tap(AboutBack);
    assert(ui.page==Page::Home);
    tap(PracticeHome);
    assert(ui.page==Page::Radar && ui.drill==Drill::Practice);

    const auto& flight=ui.traffic.flights[Arrival];
    const int x=int(flight.pos.x), y=int(flight.pos.y), initial=flight.targetHeading;
    hold(x,y);
    assert(ui.selected==Arrival && !ui.dragging);
    hold(x,y-60);
    assert(ui.dragging && ui.routeHeading()==0);
    hold(x,y); // Dragging back to the aircraft cancels a clearance.
    poll();
    poll();
    assert(!ui.dragging && issued==0 && flight.targetHeading==initial);

    hold(x,y);
    hold(x+60,y);
    poll(raw(390,40),800); // An isolated outlier must not change the heading.
    assert(ui.dragging && ui.routeHeading()==90);
    poll();
    assert(ui.dragging && issued==0 && flight.targetHeading==initial);
    poll(raw(x+60,y),800);
    poll();
    assert(ui.dragging && issued==0);
    poll();
    poll();
    assert(!ui.dragging && issued==1 && flight.targetHeading==90);

    // The radio panel toggles on release. A missed poll must not toggle it twice.
    hold(19,14);
    poll();
    assert(!ui.radioPanel);
    hold(19,14);
    poll();
    poll();
    assert(ui.radioPanel);
    const int volume=ui.com.volume;
    tap(Quieter);
    assert(ui.com.volume==volume-1);
    tap(Louder);
    assert(ui.com.volume==volume);
    tap(Mute);
    assert(ui.com.muted);
    tap(Mute);
    assert(!ui.com.muted && issued==1);
    std::puts("Passed resistive calibration, noisy contacts, heading drags and radio controls.");
}
