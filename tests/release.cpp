#include "../src/graphics/Screen.h"
#include "../src/graphics/ShiftReport.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace atc;

void testRelease() {
    using Pixels=std::vector<Color>;
    Pixels pixels(Width*Height),map(pixels),panel(pixels),full(pixels),background(pixels);
    Screen screen{pixels.data(),map.data()},reference{full.data(),background.data()};
    reference.testPattern(0,0,0);
    assert(full[Width*Targets[0].y+Targets[0].x]==rgb(0x40dcff));
    assert(full[Width*50+70]==rgb(0xff0000));
#if ATC_DEVELOPER_MODE
    // The diagnostics reset shortcut must disappear during a scored shift.
    const int pair=(PairButton.y+5)*Width+PairButton.x+5;
    const auto button=full[pair];
    reference.testPattern(0,0,0,false,true);
    assert(full[pair]!=button && full[pair]==full[0]);
#else
    // Public diagnostics have no benchmark entry or exercise reset.
    assert(full[Width*10+300]==full[0] && full[Width*245+240]==full[0]);
    const auto practice=full;
    reference.testPattern(0,0,0,true,true);
    assert(full==practice);
#endif
    reference.testPattern(5,0,0);
    for (Point p:Targets) assert(full[int(p.y)*Width+int(p.x)]==rgb(0x60e5b1));
    Controls ui;
    auto refresh=[&](bool changed) {
        screen.paint(ui,changed,changed);
        screen.changed.visit([&](Box b) {
            for (int y=b.y;y<b.y+b.h;++y) {
                const int k=y*Width+b.x;
                memcpy(&panel[k],&pixels[k],b.w*sizeof(Color));
            }
        });
        Controls copy=ui;
        reference.invalid=true;
        reference.paint(copy);
        assert(panel==full);
    };
    auto press=[&](Box b) {
        const int x=b.x+b.w/2,y=b.y+b.h/2;
        const Action down=ui.sample(true,x,y,ui.elapsed());
        const Action up=ui.sample(false,x,y,ui.elapsed());
        refresh(down!=Action::None || up!=Action::None);
    };
    const Box menu{380,0,96,30};
    for (int id=0;id<ShiftChoices;++id) {
        ui.home();
        ui.choice=id;
        press(StartHome);
        press(menu);
        assert(ui.shiftPaused() && !ui.com.active());
        const auto rev=ui.com.revision;
        cue::Block block;
        for (int i=0;i<1500;++i) ui.com.render(block);
        for (const auto& sample:block) assert(!sample.left && !sample.right);
        refresh(ui.advance(15000));
        assert(ui.shift.ms==0 && !ui.shift.conflicts && rev==ui.com.revision);
        press(PauseRestart);
        assert(ui.pending==Leave::Restart && !ui.advance(ShiftMs));
        press(KeepShift);
        press(PauseResume);
        assert(!ui.shiftPaused() && ui.com.active());
        ui.advance(2000);
        press(menu);
        press(PauseHome);
        assert(ui.shiftPaused() && ui.shift.ms==2000);
        press(DiscardShift);
        assert(ui.page==Page::Home && ui.career.shifts==0 && !ui.savePending);
    }
    press(LearnHome);
    assert(ui.lesson==1 && ui.shift.scenario==0);
    press(PlanButton);
    assert(ui.lesson==1 && !ui.advance(ShiftMs));
    press(LessonExit);
    assert(ui.page==Page::Home && ui.choice==3);
    press(LearnHome);
    for (int step=1;step<=4;++step) {
        assert(ui.lesson==step && ui.shift.focus==step-1 && !ui.advance(ShiftMs));
        press(step==4?PlanButton:NowButton);
    }
    assert(ui.lesson==5 && ui.shift.flights[3].state==State::Queued && !ui.savePending);
    press(LessonExit);
    assert(ui.lesson==5);
    press(LessonStart);
    assert(ui.choice==0 && !ui.lesson && !ui.shift.ms && !ui.recording.count);
    press(menu);
    press(PauseHome);
    press(DiscardShift);
    press(RandomHome);
    const auto seed=ui.shift.seed;
    assert(seed && ui.shift.booking(0).departure);
    const char* code=ui.shift.booking(0).code;
    press(NowButton);
    assert(ui.recording.count==1);
    press(menu);
    press(PauseRestart);
    press(DiscardShift);
    assert(ui.shift.seed==seed && !ui.recording.count && !strcmp(code,ui.shift.booking(0).code));
    press(NowButton);
    ui.advance(ShiftMs);
    refresh(true);
    assert(ui.savePending && !ui.career.shifts && !ui.career.total());
    assert(ui.career.randomBest[0]==ui.shift.score() && ui.career.best[0]==-1);
    ui.savePending=false;
    press(WatchShift);
    assert(ui.watching && ui.shift.seed==seed && !strcmp(code,ui.shift.booking(0).code));
    press(WatchExit);
    assert(ui.shift.finished() && !ui.savePending && ui.shift.score()==ui.career.randomBest[0]);
    press(RetryShift);
    assert(ui.shift.seed==seed && ui.shift.ms==0);
    press(menu);
    press(PauseHome);
    press(DiscardShift);
    press(RandomHome);
    assert(ui.shift.seed && ui.shift.seed!=seed);
    ui.storageOK=false;
    ui.advance(ShiftMs);
    assert(!ui.savePending);
    ui.startDrill(Drill::Shift);
    ui.advance(ShiftMs);
    assert(!ui.savePending);
    ui.startDrill(Drill::Crossing);
    ui.advance(21450);
    refresh(true);
    assert(ui.result.finished());
    press(DrillRetry);
    assert(!ui.result.finished() && !ui.elapsed() && ui.drill==Drill::Crossing);
    fprintf(stderr,"Passed pause and abandon, guided lesson, random shift UI, saved scores and drill navigation.\n");
}
