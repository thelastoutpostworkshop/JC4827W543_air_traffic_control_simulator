#include "../src/graphics/Screen.h"
#include "../src/graphics/ShiftReport.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <vector>

using namespace atc;

namespace {
void saves() {
    Career c;
    assert(c.total()==0 && c.shifts==0 && !std::strcmp(c.rank(),"Trainee"));
    assert(Career::stars(199)==0 && Career::stars(200)==1);
    assert(Career::stars(449)==1 && Career::stars(450)==2);
    assert(Career::stars(649)==2 && Career::stars(650)==3);
    assert(c.finish(0,0) && c.best[0]==0 && c.best[1]==-1);
    assert(c.finish(0,700) && c.total()==3 && !std::strcmp(c.rank(),"Controller"));
    assert(!c.finish(0,700) && !c.finish(0,410) && c.best[0]==700 && c.total()==3);
    assert(c.finish(2,650) && c.finish(1,565) && c.finish(3,240));
    Career loaded;
    assert(loaded.restore(c.pack()));
    assert(loaded.shifts==7 && loaded.last==3 && loaded.total()==9);
    assert(!std::strcmp(loaded.rank(),"Supervisor"));
    for (int i=0;i<ShiftChoices;++i) assert(c.best[i]==loaded.best[i]);
    assert(loaded.finish(1,700) && loaded.finish(3,698) && loaded.total()==12);
    assert(!std::strcmp(loaded.rank(),"Tower chief"));
    auto data=c.pack();
    data.version=2;
    assert(!loaded.restore(data));
    data=c.pack();
    data.last=ShiftChoices;
    assert(!loaded.restore(data));
    data=c.pack();
    data.points[1]=702;
    assert(!loaded.restore(data));
    data=c.pack();
    data.shifts=0;
    assert(!loaded.restore(data) && loaded.total()==12);
}

void screenFlow() {
    using Pixels=std::vector<Color>;
    Pixels frame(Width*Height),map(frame),panel(frame),baseline(frame),base(frame);
    Screen display{frame.data(),map.data()},reference{baseline.data(),base.data()};
    display.begin();
    reference.begin();
    Controls ui;
    ui.home(true);
    ui.com.muted=true;
    auto paint=[&](bool header,bool bar) {
        Controls copy=ui;
        display.paint(ui,header,bar);
        display.changed.visit([&](Box b) {
            for (int row=b.y;row<b.y+b.h;++row) {
                int i=row*Width+b.x;
                std::copy_n(frame.begin()+i,b.w,panel.begin()+i);
            }
        });
        reference.invalid=true;
        reference.paint(copy);
        assert(panel==baseline);
    };
    auto touch=[&](Box box) {
        const int x=box.x+box.w/2,y=box.y+box.h/2;
        const Action a=ui.sample(true,x,y,ui.elapsed());
        assert(ui.sample(true,x,y,ui.elapsed()+30)==Action::None);
        const Action b=ui.sample(false,x,y,ui.elapsed()+50);
        paint(false,a!=Action::None || b!=Action::None);
        return a==Action::None?b:a;
    };
    auto advance=[&](uint32_t delta) {
        const auto t=ui.elapsed();
        const bool bar=ui.advance(delta);
        paint(t/1000!=ui.elapsed()/1000,bar);
    };

    paint(true,true);
    const Pixels opening=panel;
    for (uint32_t t=0;t<IntroMs;t+=33) {
        advance(std::min<uint32_t>(33,IntroMs-t));
        assert(std::equal(opening.begin()+Width*PortTab.y,opening.end(),panel.begin()+Width*PortTab.y));
        display.changed.visit([](Box b){ assert(b.y<PortTab.y); });
    }
    assert(ui.homeMs==IntroMs && panel!=opening);
    const Pixels idle=panel;
    advance(SkyPeriodMs-1);
    assert(ui.homeMs==IntroMs+SkyPeriodMs-1);
    advance(1);
    assert(ui.homeMs==IntroMs && panel==idle);
    advance(123456);
    assert(!ui.elapsed() && !ui.com.active() && panel!=idle && ui.homeMs==IntroMs+123456%SkyPeriodMs);
    const Pixels home=panel;
    advance(0);
    display.changed.visit([](Box){ assert(false); });
    assert(touch(CareerHome)==Action::Menu && ui.page==Page::Career);
    assert(touch(CareerBack)==Action::Menu && panel==home);
    assert(touch(AboutHome)==Action::Menu && ui.page==Page::About);
    const Pixels about=panel;
    assert(about!=home);
    for (Box background : {LakeTab,StartHome,PracticeHome,HomeJet,CareerHome}) {
        assert(touch(background)==Action::None && ui.page==Page::About && panel==about);
    }
    advance(15000);
    assert(display.changed.count()==0 && panel==about && !ui.elapsed() && !ui.savePending);
    assert(touch(AboutHelp)==Action::Menu && ui.page==Page::Help);
    const Pixels help=panel;
    assert(help!=about && help!=home);
    for (Box background : {AboutHelp,AboutHome,LakeTab,StartHome,PracticeHome,HomeJet,Box{369,154,2,2}}) {
        assert(touch(background)==Action::None && ui.page==Page::Help && panel==help);
    }
    advance(15000);
    assert(display.changed.count()==0 && panel==help && !ui.elapsed() && !ui.savePending);
    assert(touch(AboutBack)==Action::Menu && ui.page==Page::About && panel==about);
    assert(touch(AboutBack)==Action::Menu && panel==home);
    assert(touch(HomeJet)==Action::Intro && ui.homeMs==0 && panel==opening);
    advance(IntroMs-1);
    assert(touch(HomeJet)==Action::Changed && ui.homeMs==IntroMs);
    for (Box choice : {LakeTab,NightButton}) {
        assert(touch(HomeJet)==Action::Intro);
        advance(540);
        assert(touch(choice)==Action::Menu && ui.homeMs==IntroMs);
    }
    assert(ui.choice==3 && panel!=home);
    assert(touch(HomeJet)==Action::Intro);
    advance(375);
    assert(touch(AboutHome)==Action::Menu && ui.homeMs==IntroMs && panel==about);
    assert(touch(AboutHelp)==Action::Menu && ui.choice==3 && panel==help);
    assert(touch(AboutBack)==Action::Menu && ui.choice==3 && panel==about);
    assert(touch(AboutBack)==Action::Menu && ui.page==Page::Home && ui.choice==3 && ui.com.muted);
    assert(touch(HomeJet)==Action::Intro);
    constexpr uint32_t frames=(IntroMs+66)/67;
    for (uint32_t i=0;i<frames;++i) advance(67);
    assert(ui.homeMs==frames*67 && !ui.elapsed() && ui.com.muted);
    assert(touch(HomeJet)==Action::Intro);
    assert(touch(StartHome)==Action::Drill && ui.shift.scenario==3);
    assert(!ui.shift.ms && ui.homeMs==IntroMs);
    assert(display.mapScenario==3 && ui.shift.warning.active());
    assert(touch(PlanButton)==Action::ShiftOrder); // WJA217 at 0:30
    advance(1200);
    assert(touch(NowButton)==Action::ShiftOrder); // ACA452
    advance(20000);
    assert(ui.shift.passWait() && touch(NowButton)==Action::None);
    touch({140,0,215,30});
    touch(ForecastButton);
    assert(ui.weatherAhead && ui.shift.passWait()==10390);
    touch(WeatherButton);
    assert(!ui.weather && !ui.weatherAhead);
    touch({430,220,50,52});
    assert(!ui.weatherPanel && touch(NowButton)==Action::None);
    touch({140,0,215,30});
    touch(WeatherButton);
    touch({430,220,50,52});
    assert(ui.weather && !ui.weatherPanel);
    advance(11000);
    assert(touch(NowButton)==Action::ShiftOrder); // JBU624
    advance(42800);
    assert(ui.shift.focus==FuelFlight);
    assert(touch(NowButton)==Action::ShiftOrder); // UAL385
    assert(touch(PlanButton)==Action::ShiftOrder); // POE348
    advance(42000);
    assert(ui.shift.passWait() && touch(NowButton)==Action::None);
    advance(12000);
    assert(touch(NowButton)==Action::ShiftOrder); // DAL790
    advance(18000);
    assert(touch(PlanButton)==Action::ShiftOrder); // AAL785
    advance(33000);
    assert(ui.shift.finished() && ui.shift.score()==700 && ui.personalBest);
    assert(ui.savePending && ui.career.total()==3 && ui.career.shifts==1);
    ui.savePending=false;
    assert(ui.recording.count==7);
    const Pixels report=panel;
    advance(1200);
    assert(!ui.savePending);
    touch(WatchShift);
    assert(ui.watching && ui.speed==4 && ui.recording.played==1);
    advance(1000);
    assert(ui.shift.ms==4000 && ui.recording.played==2);
    touch(WatchPause);
    advance(4000);
    assert(ui.paused && ui.shift.ms==4000);
    touch(WatchSpeed);
    assert(ui.speed==8);
    touch(WatchSpeed);
    assert(ui.speed==1);
    touch(WatchPause);
    advance(1500);
    assert(ui.shift.ms==5500 && !ui.com.active() && ui.com.muted);
    assert(touch({380,0,100,30})==Action::None && !ui.drillPanel);
    touch(WatchExit);
    assert(!ui.watching && panel==report && !ui.savePending && ui.career.shifts==1);
    touch(WatchShift);
    for (int i=0;i<200;++i) advance(225);
    assert(!ui.watching && panel==report && !ui.savePending && ui.career.shifts==1);

    touch(RetryShift);
    assert(ui.shift.ms==0 && ui.shift.scenario==3 && !ui.recording.count);
    advance(ShiftMs);
    assert(!ui.personalBest && ui.savePending && ui.career.best[3]==700);
    assert(ui.career.shifts==2);
    ui.savePending=false;
    touch(ExitShift);
    assert(ui.page==Page::Home && ui.choice==3);
    touch(CareerHome);
    touch(CareerBack);
    touch(PracticeHome);
    assert(ui.drill==Drill::Practice && display.mapScenario==0);
    for (int id=0;id<TimetableCount;++id) {
        touch({380,0,100,30});
        assert(ui.drillPanel);
        if (ui.inShift()) {
            touch(PauseHome);
            assert(ui.pending==Leave::Home);
            touch(DiscardShift);
        } else touch(HomeButton);
        assert(ui.page==Page::Home);
        touch(id<2?PortTab:LakeTab);
        touch(id%2?NightButton:DayButton);
        touch(StartHome);
        advance(1230);
        assert(display.mapScenario==id && ui.shift.scenario==id && ui.career.shifts==2);
        assert(!ui.savePending);
    }
}
} // namespace

void testCareer() {
    saves();
    screenFlow();
}
