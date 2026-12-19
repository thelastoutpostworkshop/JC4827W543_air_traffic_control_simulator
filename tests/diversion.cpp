#include "../src/graphics/DiversionMap.h"
#include "../src/graphics/Screen.h"
#include "../src/graphics/Weather.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>

using namespace atc;

namespace {
Action press(Controls& ui,int x,int y=246) {
    const Action action=ui.sample(true,x,y,ui.elapsed());
    ui.sample(false,x,y,ui.elapsed());
    return action;
}

void turn(Controls& ui,Point target,Outcome expected) {
    const auto& a=ui.traffic.flights[Arrival];
    const int before=a.targetHeading;
    ui.sample(true,int(roundf(a.pos.x)),int(roundf(a.pos.y)),ui.elapsed());
    ui.sample(true,int(target.x),int(target.y),ui.elapsed());
    ui.layout();
    assert(ui.dragging && ui.diversion.preview.kind==expected && a.targetHeading==before);
    const auto release=ui.sample(false,0,0,ui.elapsed());
    assert(release==Action::Issued && ui.diversion.risk.kind==expected);
}

uint32_t landViaBay(uint32_t fps,bool drag) {
    Controls ui;
    ui.startDrill(Drill::Diversion);
    const auto& a=ui.traffic.flights[Arrival];
    const auto& d=ui.diversion;
    assert(ui.traffic.diversion && ui.selected==Arrival && d.blocked);
    assert(press(ui,250)==Action::None && a.stage==Stage::Approach);
    const int target=Diversion::bayHeading(a.pos);
    if (drag) turn(ui,Bay,Outcome::Flying);
    else assert(press(ui,150)==Action::Issued);
    assert(a.targetHeading==target && !d.risk.active());
    for (uint32_t n=1;n<=fps*90 && !d.finished();++n) {
        ui.advance(n*1000/fps-ui.elapsed());
        if (n==fps*21) {
            assert(d.captured && !d.blocked);
            assert(press(ui,250)==Action::Cleared && a.stage==Stage::Final);
        }
    }
    assert(d.result==Outcome::Parked && a.stage==Stage::Landed && ui.traffic.occupant()<0);
    return ui.elapsed();
}

void hazards() {
    for (Point p:Ridge) {
        assert(Diversion::hazard(p,2999,0)==Outcome::Terrain);
        assert(Diversion::hazard(p,3000,0)!=Outcome::Terrain);
        assert(Diversion::hazard(p,0,0)==Outcome::Flying);
    }
    for (uint32_t t:{0u,16825u,31275u,90000u}) {
        for (int y=MapTop;y<MapBottom;y+=7) for (int x=0;x<Width;x+=7) {
            const Point p{float(x),float(y)};
            const bool wet=Weather::stormAt(p,DiversionOffset+t);
            assert(Diversion::hazard(p,3000,t)==(wet?Outcome::Storm:Outcome::Flying));
        }
    }
    Controls ui;
    ui.startDrill(Drill::Diversion);
    turn(ui,{95,59},Outcome::Terrain);
    ui.advance(JoinLimit);
    assert(ui.diversion.result==Outcome::Terrain && ui.diversion.affected==Arrival);

    // This late turn clips a storm edge for less than half a second.
    ui.startDrill(Drill::Diversion);
    ui.advance(14000);
    turn(ui,Bay,Outcome::Storm);
    ui.advance(4000);
    assert(ui.diversion.result==Outcome::Storm);

    // A departure cleared just before the fix keeps Rejoin unavailable.
    ui.startDrill(Drill::Diversion);
    assert(press(ui,150)==Action::Issued);
    ui.advance(14000);
    assert(ui.traffic.clear(Departure,Clearance::Takeoff));
    ui.advance(7000);
    assert(ui.diversion.captured && ui.traffic.occupant()==Departure && ui.diversion.blocked);
    assert(press(ui,250)==Action::None);
    assert(ui.traffic.flights[Arrival].stage==Stage::Approach);

    // A short head-on encounter close to spawn happens before the storm.
    for (int vertical:{SeparationFt-1,SeparationFt}) {
        ui.startDrill(Drill::Diversion);
        auto& a=ui.traffic.flights[Arrival];
        auto& b=ui.traffic.flights[Overflight];
        b.pos={a.pos.x+45,a.pos.y};
        b.altitudeFt=b.targetAltitude=a.altitudeFt+vertical;
        ui.advance(250);
        const bool unsafe=vertical<SeparationFt;
        assert((ui.conflict.kind==Risk::Traffic)==unsafe);
        ui.advance(2000);
        assert(ui.diversion.result==(unsafe?Outcome::Separation:Outcome::Flying));
    }
    ui.startDrill(Drill::Diversion);
    ui.traffic.command(Arrival,110,2000,160);
    ui.advance(JoinLimit+1);
    assert(ui.diversion.result==Outcome::Timeout && ui.elapsed()==JoinLimit);
}

void drillDisplay() {
    Controls ui;
    using Pixels=std::vector<Color>;
    Pixels frame(Width*Height),map(Width*Height),panel(Width*Height);
    Pixels full(Width*Height),base(Width*Height);
    Screen display{frame.data(),map.data()},reference{full.data(),base.data()};
    display.begin();
    reference.begin();
    auto draw=[&](uint32_t delta,int x=-1,int y=246) {
        const uint32_t before=ui.elapsed();
        const bool bar=ui.advance(delta);
        if (x>=0) press(ui,x,y);
        Controls copy=ui;
        display.paint(ui,before/1000!=ui.elapsed()/1000,bar || x>=0);
        display.changed.visit([&](Box b) {
            for (int row=b.y;row<b.y+b.h;++row) {
                const int at=row*Width+b.x;
                std::copy_n(frame.begin()+at,b.w,panel.begin()+at);
            }
        });
        reference.invalid=true;
        reference.paint(copy);
        assert(panel==full);
    };
    draw(0,420,14);
    draw(0,390);
    assert(ui.diverting() && ui.weatherTime()==DiversionOffset);
    assert(ui.diversion.risk.kind==Outcome::Storm && ui.diversion.risk.id==Arrival);
    draw(250);
    draw(7000);
    draw(10000);
    assert(ui.diversion.result==Outcome::Storm && ui.elapsed()<=17000);
    const uint32_t impact=ui.elapsed();
    const Point p=ui.traffic.flights[Arrival].pos;
    assert(Weather::stormAt(p,ui.weatherTime()));
    draw(2000);
    assert(ui.elapsed()==impact);
    // Hiding the weather or displaying the forecast cannot alter collisions.
    for (int x:{245,360}) {
        draw(0,300);
        assert(ui.diverting() && ui.elapsed()==0 && !ui.diversion.finished());
        draw(0,230,14);
        draw(0,x);
        assert(ui.weatherPanel && (x==245?ui.weatherAhead:!ui.weather));
        draw(impact-1);
        assert(!ui.diversion.finished());
        draw(1);
        assert(ui.diversion.result==Outcome::Storm && !ui.weatherPanel && !ui.weatherAhead);
    }
    draw(0,300);
    draw(0,150);
    draw(19500);
    draw(1500);
    assert(ui.diversion.captured);
    draw(0,250);
    draw(50000);
    assert(ui.diversion.result==Outcome::Parked);
    draw(0,418);
    assert(ui.drill==Drill::Practice && !ui.traffic.diversion && !ui.diversion.captured);
}
} // namespace

void testDiversion() {
    const uint32_t finish=landViaBay(30,false);
    for (uint32_t fps:{15u,30u,60u}) {
        assert(landViaBay(fps,true)==finish);
        assert(landViaBay(fps,false)==finish);
    }
    hazards();
    drillDisplay();
}
