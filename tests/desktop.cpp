// Native preview uses the firmware's renderer and hit testing, without Arduino.
#include "../src/graphics/Screen.h"
#include "../src/audio/Cue.h"
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace atc;

void testAudio() {
    cue::Chime sound;
    sound.init();
    for (int count : {cue::selectionBlocks, cue::testBlocks}) {
        assert(sound.block(0,count)[0].left == 0);
        assert(sound.block(count-1,count)[cue::frames-1].left == 0);
        for (int n=0; n<count; ++n) {
            const auto& block=sound.block(n,count);
            assert(block[2].left || block[4].left || block[6].left);
            int crossings=0, peak=0;
            for (int i=0; i<cue::frames; ++i) {
                assert(block[i].left == block[i].right);
                peak=std::max(peak,std::abs(int(block[i].left)));
                if (i && block[i-1].left<=0 && block[i].left>0) ++crossings;
            }
            assert(peak <= cue::peak && peak>cue::peak*9/10);
            assert(crossings == (n<count/2 ? 9 : 13));
        }
    }
}

void testIntroAudio();
void testResistiveTouch();
void testTraffic();
void testRunway();
void testWave();
void testRadio();
void testRush();
void testSeparation();
void testShift();
void testShiftTrack();
void testShiftLabels();
void testWeather();
void testCanvas();
void testTiles();
void testLabelMotion();
void testPerformance();
void testDiversion();
void testPriority();
void testMayday();
void testTimetables();
void testRecording();
void testCareer();
void testStorage();
void testDrillResults();
void testRelease();

Action tap(Controls& ui,int x,int y=246) {
    const uint32_t now=ui.traffic.ms;
    Action action=ui.sample(true,x,y,now);
    ui.sample(false,x,y,now);
    return action;
}

void testControls() {
    Controls ui;
    for (int i=0;i<FlightCount;++i) {
        auto f=ui.traffic.flights[i];
        tap(ui,int(f.pos.x),int(f.pos.y));
        assert(ui.selected==i);
        tap(ui,450);
        assert(ui.selected==-1);
        tap(ui,80+160*i);
        assert(ui.selected==i);
        tap(ui,2,210);
        assert(ui.selected==-1);
    }
    tap(ui,240);
    tap(ui,80);
    assert(ui.edit==Field::None && ui.traffic.flights[1].stage==Stage::Ready);
    const auto& f=ui.traffic.flights[0];
    ui.sample(true,68,174,0);
    ui.sample(true,68,74,20);
    assert(ui.dragging && ui.routeHeading()==0 && f.targetHeading==70);
    ui.sample(true,70,172,40);
    ui.sample(false,0,0,50);
    assert(!ui.dragging && f.targetHeading==70);
    ui.sample(true,68,174,100);
    ui.sample(true,120,174,200);
    assert(ui.routeHeading()==90 && f.targetHeading==70);
    const Action release=ui.sample(false,0,0,300);
    assert(release==Action::Issued && f.targetHeading==90);
    tap(ui,360);
    assert(ui.vectors);
    tap(ui,174);
    tap(ui,140);
    assert(ui.draft==85 && f.targetHeading==90);
    tap(ui,380);
    assert(f.targetHeading==85);
    tap(ui,275);
    ui.sample(true,300,246,100);
    ui.sample(true,300,246,510);
    assert(ui.draft==2500);
    ui.sample(true,300,246,520);
    ui.sample(false,0,0,530);
    assert(ui.draft==3000 && f.targetAltitude==2000);
    tap(ui,450);
    assert(f.targetAltitude==2000 && ui.selected==0);
    tap(ui,275);
    tap(ui,300);
    tap(ui,380);
    tap(ui,375);
    tap(ui,140);
    tap(ui,380);
    assert(f.targetSpeed==150 && f.targetAltitude==2500 && f.targetHeading==85);
    ui.advance(3000);
    assert(f.speedKt==150 && f.altitudeFt==2500 && f.heading()==85);
    // Verify the editor limits, heading wrap and cancellation.
    tap(ui,275);
    for (int i=0;i<25;++i) tap(ui,140);
    assert(ui.draft==MinAltitude);
    for (int i=0;i<25;++i) tap(ui,300);
    assert(ui.draft==MaxAltitude);
    tap(ui,450);
    tap(ui,375);
    for (int i=0;i<25;++i) tap(ui,140);
    assert(ui.draft==MinSpeed);
    for (int i=0;i<25;++i) tap(ui,300);
    assert(ui.draft==MaxSpeed);
    tap(ui,450);
    tap(ui,174);
    for (int i=0;i<18;++i) tap(ui,140);
    assert(ui.draft==355);
    tap(ui,300);
    assert(ui.draft==0);
    tap(ui,12,40);
    assert(f.targetHeading==85 && f.targetSpeed==150 && f.targetAltitude==2500);

    ui.reset(true);
    tap(ui,225,97);
    assert(ui.count==2 && ui.selected==-1);
    Box right=ui.choiceBox(1);
    tap(ui,right.x+right.w/2);
    assert(ui.selected==2 && ui.count==0 && ui.edit==Field::None);
    tap(ui,225,97);
    assert(ui.count==2 && ui.selected==-1);
    tap(ui,135);
    assert(ui.selected==0 && ui.edit==Field::None);
    tap(ui,225,97);
    tap(ui,450);
    assert(ui.count==0 && ui.selected==-1);

    // A drag cannot override the boundary turn or issue a stale heading.
    ui.reset();
    ui.traffic.command(0,180,2000,160);
    ui.sample(true,68,174,0);
    ui.sample(true,160,174,10);
    while (!f.returning && ui.traffic.ms<15000) ui.advance(25);
    assert(f.returning && !ui.dragging);
    int inward=f.targetHeading;
    ui.sample(false,0,0,ui.traffic.ms);
    tap(ui,360);
    tap(ui,174);
    assert(f.targetHeading==inward && ui.edit==Field::None);
    tap(ui,375);
    tap(ui,300);
    tap(ui,380);
    assert(f.targetSpeed==170 && f.targetHeading==inward);
}

void testLiveRadio() {
    Controls ui;
    cue::Block audio;
    ui.advance(700);
    assert(ui.com.active() && !strcmp(ui.com.callsign(),"ACA452"));
    for (int i=0;i<40;++i) {
        ui.com.render(audio);
        ui.advance(10);
    }
    // Issue a heading to another aircraft during the first transmission.
    const auto& f=ui.traffic.flights[Overflight];
    const int x=int(f.pos.x), y=int(f.pos.y);
    ui.sample(true,x,y,1100);
    ui.sample(true,x+50,y,1150);
    ui.sample(false,0,0,1200);
    assert(f.targetHeading==90 && ui.com.pending()==1);
    tap(ui,201,155);
    assert(ui.selected==Departure);
    for (int i=0;i<600 && strcmp(ui.com.callsign(),"ACA452")==0;++i) {
        ui.com.render(audio);
        ui.advance(10);
    }
    assert(ui.com.active() && !strcmp(ui.com.callsign(),"AFR831"));
    assert(strstr(ui.com.caption(),"090") && f.heading()==90);
    tap(ui,19,14);
    assert(ui.radioPanel);
    tap(ui,126);
    tap(ui,267);
    assert(ui.com.volume==2 && ui.com.muted);
    ui.com.render(audio);
    for (auto s:audio) assert(!s.left && !s.right);
    tap(ui,183);
    tap(ui,267);
    tap(ui,370);
    assert(ui.com.pending()==1 && ui.com.volume==3 && !ui.com.muted);
    tap(ui,450);
    assert(!ui.radioPanel && ui.selected==Departure);
    ui.reset();
    ui.advance(LowFuelMs);
    assert(ui.traffic.flights[Arrival].lowFuel && ui.com.active());
    assert(!strcmp(ui.com.caption(),"LOW FUEL"));
}

void testAlerts() {
    Controls ui;
    tap(ui,16,14);
    tap(ui,260);
    assert(ui.com.muted);
    auto drill=[&](int x,Drill mode) {
        tap(ui,420,14);
        assert(ui.drillPanel && !ui.radioPanel);
        assert(tap(ui,x)==Action::Drill);
        assert(!ui.drillPanel && ui.drill==mode && ui.com.muted);
    };
    auto silent=[&]() {
        cue::Block block;
        ui.com.render(block);
        for (auto frame:block) assert(!frame.left && !frame.right);
    };
    drill(170,Drill::Crossing);
    const Conflict& risk=ui.conflict;
    assert(risk.kind==Risk::Traffic && !risk.urgent() && risk.seconds()==22);
    ui.advance(11449);
    assert(risk.seconds()==11 && !risk.urgent());
    ui.com.say("ACA452",radio::Call::Inbound);
    ui.advance(1);
    assert(risk.seconds()==10 && risk.urgent() && !strcmp(ui.com.callsign(),"TOWER"));
    silent();
    const auto& a=ui.traffic.flights[Arrival];
    ui.sample(true,int(a.pos.x),89,11450);
    ui.sample(true,int(a.pos.x),180,11475);
    assert(ui.dragging && risk.active());
    assert(ui.sample(false,0,0,11500)==Action::Issued);
    assert(!risk.active() && a.targetHeading==180 && strcmp(ui.com.callsign(),"TOWER"));
    drill(170,Drill::Crossing);
    ui.advance(21450);
    assert(ui.result.finished() && !ui.result.success() && !risk.active());
    ui.advance(8000);
    assert(!risk.active() && ui.elapsed()==21450);
    assert(tap(ui,100)==Action::Drill && ui.drill==Drill::Practice);

    drill(270,Drill::Runway);
    assert(ui.selected==Departure && risk.kind==Risk::Departure && risk.seconds()==12);
    ui.advance(2000);
    assert(risk.urgent() && !strcmp(ui.com.caption(),"RWY CONFLICT"));
    silent();
    assert(tap(ui,330)==Action::Cleared && risk.kind==Risk::Spacing);
    assert(risk.gapMs==11000 && ui.showSpacing() && ui.traffic.occupant()==Departure);
    silent();
    tap(ui,355);
    assert(!risk.active() && !ui.showSpacing() && ui.selected==Arrival);
    assert(a.touchdownMs()==85000 && !strcmp(ui.com.callsign(),"POE348"));
    ui.advance(23000);
    assert(ui.traffic.flights[Overflight].lowFuel);
    silent();
    // The first warning has finished when the pilot reports ready.
    // A new conflicting pair on the same runway should interrupt that call.
    drill(270,Drill::Runway);
    ui.advance(2000);
    for (int i=0;i<220;++i) silent();
    ui.advance(5300);
    assert(!strcmp(ui.com.callsign(),"POE348"));
    assert(tap(ui,330)==Action::Cleared && !strcmp(ui.com.callsign(),"TOWER"));
    assert(risk.kind==Risk::Spacing);
    drill(270,Drill::Runway);
    tap(ui,165);
    assert(!risk.active());
    ui.advance(30000);
    assert(tap(ui,330)==Action::Cleared && ui.traffic.occupant()==Departure);
    for (int i=0;i<3400;++i) {
        ui.advance(10);
        assert(!risk.active());
        silent();
    }
    assert(ui.traffic.flights[Overflight].stage==Stage::Landed);
    assert(ui.result.success());
    assert(tap(ui,100)==Action::Drill && ui.drill==Drill::Practice);
    assert(ui.selected==-1 && !ui.traffic.rush && !risk.active());
    tap(ui,60);
    tap(ui,250);
    assert(a.stage==Stage::Final);
    ui.advance(a.remainingMs-RunwayMs);
    tap(ui,450);
    tap(ui,240);
    assert(!risk.active());
    ui.advance(StepMs);
    assert(risk.kind==Risk::Departure && tap(ui,345)==Action::None);
    tap(ui,180);
    assert(!risk.active());
}

void test(Screen screen) {
    testAudio();
    testIntroAudio();
    testWave();
    testRadio();
    testLiveRadio();
    testTraffic();
    testRunway();
    testSeparation();
    testShift();
    testShiftTrack();
    testShiftLabels();
    testWeather();
    testCanvas();
    testTiles();
    testLabelMotion();
    testPerformance();
    testDiversion();
    testPriority();
    testMayday();
    testTimetables();
    testRecording();
    testCareer();
    testStorage();
    testDrillResults();
    testRelease();
    fprintf(stderr,"Passed intro levels, release, replay, animation and immediate menu taps.\n");
    fprintf(stderr,"Passed Lake Haven runway 12, PASS timing, weather interlocks and radio.\n");
    fprintf(stderr,"Passed airport menus, About navigation, four shift schedules, career saves and instant replays.\n");
    fprintf(stderr,"Passed Mayday priority, runway inspection, reopening and emergency replay.\n");
    fprintf(stderr,"Passed diversion entry, BAY vectors, terrain, storm timing, separation and replay.\n");
    testRush();
    testAlerts();
    testControls();
    testResistiveTouch();
    constexpr Box checks[]={SpeakerButton,BackButton,
#if ATC_DEVELOPER_MODE
                            PairButton,BenchButton,
#endif
    };
    for (Point target : Targets) {
        for (Box b : checks)
            assert(!b.contains(int(target.x),int(target.y),23));
    }
    std::vector<Color> baseline(Width*Height);
    static std::vector<Color> panel(Width*Height);
    std::vector<Color> saved(Width*Height);
    TileHistory history{saved.data()};
    Screen reference{baseline.data(),screen.map};
    const auto defaults=screen.renderModes();
    const bool fast=Weather::hasAssembly();
    assert(defaults.canvas.graphics==fast && defaults.canvas.text==fast);
    assert(defaults.packed==fast && defaults.combined==fast);
    assert(defaults.weather==(fast?WxRenderer::Hybrid:WxRenderer::Cpp));
    assert(defaults.tiles==(fast?TileMode::Asm:TileMode::All));
#if ATC_DEVELOPER_MODE
    for (const auto& row:screen.bench.rows) assert(row.fast==Weather::hasAssembly());
    assert(screen.bench.tiles.mode==(Weather::hasAssembly()?TileMode::Asm:TileMode::All));
    screen.bench=Benchmarks{true};
    const auto optimized=screen.renderModes();
    assert(optimized.canvas.graphics && optimized.canvas.text && optimized.packed && optimized.combined);
    assert(optimized.weather==WxRenderer::Hybrid && optimized.tiles==TileMode::Asm);
#endif
    Controls ui;
    auto checkFrame=[&](bool header,bool footer,bool hintOnly=false) {
        screen.paint(ui,header,footer,hintOnly);
        history.present(screen.frame,screen.changed,TileMode::Asm,true,
                        [](const Color* frame,int x,int y,int w,int h,bool) {
            assert(x>=0 && y>=0 && x+w<=Width && y+h<=Height && h<=16);
            for(int row=y;row<y+h;++row) {
                int start=row*Width+x;
                memcpy(panel.data()+start,frame+start,w*sizeof(Color));
            }
        });
        assert(history.valid && saved==panel && !memcmp(panel.data(),screen.frame,panel.size()*sizeof(Color)));
        reference.invalid=true;
        reference.paint(ui);
        if (panel!=baseline) {
            const auto p=std::mismatch(panel.begin(),panel.end(),baseline.begin()).first-panel.begin();
            fprintf(stderr,"Partial frame mismatch at %u ms, pixel %d,%d\n",unsigned(ui.elapsed()),int(p%Width),int(p/Width));
            assert(false);
        }
    };
    for (int sample=0;sample<480;++sample) {
        for (int i=0;i<FlightCount;++i) {
            auto box=ui.labels[i];
            assert(box.x>=0 && box.x+box.w<=Width);
            assert(box.y>=MapTop && box.y+box.h<=MapBottom);
            tap(ui,box.x+42,box.y+16);
            assert(ui.selected==i);
            for (int j=0;j<FlightCount;++j) {
                Point p=ui.traffic.flights[j].pos;
                assert(!box.contains(int(p.x),int(p.y),12));
                if (i==j) continue;
                auto b=ui.labels[j];
                assert(b.x+b.w<=box.x || b.x>=box.x+box.w ||
                       b.y+b.h<=box.y || b.y>=box.y+box.h);
            }
        }
        ui.selected=sample%4-1;
        checkFrame(true,true);
        uint32_t second=ui.traffic.ms/1000;
        bool returning=ui.selected>=0 && ui.traffic.flights[ui.selected].returning;
        bool barChanged=ui.advance(250);
        bool hintOnly=ui.selected>=0 && returning==ui.traffic.flights[ui.selected].returning;
        checkFrame(second!=ui.traffic.ms/1000,barChanged,hintOnly);
    }
    ui.reset();
    ui.sample(true,68,174,0);
    ui.sample(true,130,112,25);
    checkFrame(true,true);
    assert(ui.dragging && ui.routeHeading()==45);
    const auto tip=ui.path[Controls::PathSize-1];
    for (Box b : ui.labels) assert(!b.contains(int(tip.x),int(tip.y),4));
    ui.sample(false,0,0,50);
    checkFrame(false,true);
    for (int i=0;i<25;++i) {
        bool changed=ui.advance(33);
        checkFrame(false,changed,true);
    }
    // Simulate the on-board gesture sequence and the same partial transfers
    // during the countdown, including both sides of the touchdown tick.
    ui.reset();
    auto touch=[&](int x,Action expected) {
        ui.advance(0);
        Action action=tap(ui,x);
        assert(action==expected);
        checkFrame(false,action!=Action::None);
    };
    auto runFor=[&](uint32_t ms) {
        while (ms) {
            uint32_t delta=std::min(ms,137u);
            uint32_t second=ui.traffic.ms/1000;
            bool bar=ui.advance(delta);
            checkFrame(second!=ui.traffic.ms/1000,bar);
            ms-=delta;
        }
    };
    checkFrame(true,true);
    touch(50,Action::Selected);
    touch(160,Action::Cleared); // Hold
    touch(450,Action::Changed);
    touch(240,Action::Selected);
    touch(180,Action::Cleared); // Wait
    touch(320,Action::None);
    runFor(10000);
    touch(320,Action::Cleared); // Take off
    runFor(15000);
    touch(450,Action::Changed);
    touch(50,Action::Selected);
    touch(250,Action::None);    // Still occupied
    runFor(1000);
    touch(250,Action::Cleared); // Land
    runFor(ui.traffic.flights[Arrival].remainingMs);
    assert(ui.traffic.occupant()==Arrival);
    runFor(RunwayMs);
    assert(ui.traffic.flights[Arrival].stage==Stage::Landed);
    touch(220,Action::Cleared);
    assert(ui.traffic.flights[Arrival].stage==Stage::Approach);
    touch(360,Action::Changed);
    assert(ui.vectors);
    touch(450,Action::Changed);
    assert(!ui.vectors && ui.selected==Arrival);
    ui.reset(true);
    tap(ui,225,97);
    checkFrame(true,true);
    tap(ui,150);
    checkFrame(false,true);
    tap(ui,360);
    tap(ui,275);
    checkFrame(false,true);
    for (int k=0;k<=5;++k) screen.testPattern(k,120000,7100000);
    // Like RadarApp::showTest, these full-screen writes bypass the tile sender.
#if ATC_DEVELOPER_MODE
    screen.benchmarkPanel();
    screen.benchmarkPanel(true);
#endif
    history.invalidate();
    std::fill(panel.begin(),panel.end(),0);
    ui.cancel();
    checkFrame(false,false);
    ui.startDrill(Drill::Crossing);
    checkFrame(false,true);
    runFor(31000);
    ui.com.muted=true;
    ui.startDrill(Drill::Runway);
    checkFrame(false,true);
    runFor(3000);
    touch(320,Action::Cleared);
    runFor(3000);
    touch(340,Action::Cleared);
    runFor(97000);
    // Run a full shift through the shared touch handler. Use realistic
    // off-second taps and check the display after every partial refresh.
    ui.reset();
    ui.com.muted=true;
    tap(ui,425,14);
    checkFrame(true,true);
    touch(60,Action::Drill);
    assert(ui.inShift() && ui.shift.focus==0 && ui.com.muted);
    auto to=[&](uint32_t target) {
        assert(ui.shift.ms<=target);
        while (ui.shift.ms<target) {
            const uint32_t before=ui.elapsed();
            const bool bar=ui.advance(std::min(131u,target-before));
            checkFrame(before/1000!=ui.elapsed()/1000,bar);
        }
    };
    to(1750);
    touch(310,Action::ShiftOrder);
    assert(ui.shift.focus==1);
    touch(430,Action::Changed);
    assert(ui.shift.focus==-1);
    touch(60,Action::Changed);
    assert(ui.shift.focus==1);
    to(12500);
    touch(310,Action::ShiftOrder);
    to(35000);
    assert(ui.shift.focus==2);
    touch(310,Action::ShiftOrder);
    to(52500);
    assert(ui.shift.warning.urgent() && ui.shift.focus==3);
    touch(175,Action::ShiftOrder);
    assert(!ui.shift.warning.active() && ui.shift.focus==4);
    touch(310,Action::None);
    to(75000);
    touch(310,Action::ShiftOrder);
    to(102000);
    assert(ui.shift.focus==5);
    touch(310,Action::ShiftOrder);
    assert(ui.shift.focus==6);
    touch(175,Action::None);
    to(120000);
    touch(175,Action::ShiftOrder);
    to(164000);
    assert(ui.shift.score()==700 && ui.shift.completed==7 && ui.shift.occupant()==-1);
    to(180000);
    assert(ui.shift.finished() && screen.reportVisible);
    checkFrame(false,false);
    touch(350,Action::Drill);
    assert(ui.inShift() && ui.shift.ms==0 && !ui.shift.completed && !ui.shift.conflicts &&
           ui.shift.focus==0 && !screen.reportVisible && ui.com.muted);
    // A poorly timed POE348 launch can still be recovered before 3:00.
    touch(310,Action::ShiftOrder);
    to(7000);
    touch(310,Action::ShiftOrder);
    to(37000);
    touch(310,Action::ShiftOrder);
    to(53000);
    touch(310,Action::ShiftOrder);
    assert(ui.shift.warning.gapMs==11000 && ui.shift.focus==2);
    to(55000);
    touch(175,Action::ShiftOrder);
    assert(ui.shift.warning.gapMs==14000);
    touch(175,Action::ShiftOrder);
    assert(!ui.shift.warning.active());
    touch(310,Action::ShiftOrder);
    to(78000);
    touch(310,Action::ShiftOrder);
    to(102000);
    assert(ui.shift.warning.gapMs==7000 && ui.shift.focus==5);
    touch(175,Action::ShiftOrder);
    touch(310,Action::ShiftOrder);
    to(115000);
    touch(310,Action::ShiftOrder);
    to(180000);
    assert(ui.shift.score()==550 && ui.shift.completed==7 && ui.shift.conflicts==1);
    touch(350,Action::Drill);
    ui.advance(ShiftMs);
    checkFrame(true,true);
    assert(ui.shift.finished() && !ui.shift.score());
    touch(110,Action::Menu);
    assert(ui.page==Page::Home && !ui.inShift() && !screen.reportVisible && ui.com.muted);
    fprintf(stderr,"Passed shift timing, scoring, labels, routes, full touchscreen replay and report.\n");
    fprintf(stderr,"Passed separation, runway drill, muted alerts and full vs partial frames.\n");
    fprintf(stderr,"Passed WAV and radio tests, live heading readbacks, fuel, runway sequencing, hold, queues, audio, 15/30/60 FPS replay, forecasts, controls, close pair and 480 scene checks with partial redraw.\n");
}

int main(int argc,char** argv) {
    std::vector<Color> fb(Width*Height),map(Width*Height);
    Screen screen{fb.data(),map.data()};
    screen.begin();
    if (argc>1 && strcmp(argv[1],"--test")==0) {
        test(screen);
        return 0;
    }
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    radio::loadEmbedded();
    if (argc>1 && strcmp(argv[1],"--intro-demo")==0) {
        cue::Intro intro;
        intro.start();
        while (intro.active()) {
            cue::Block block;
            intro.render(block);
            fwrite(block,sizeof(block),1,stdout);
        }
        return 0;
    }
    if (argc>1 && strcmp(argv[1],"--radio-demo")==0) {
        radio::Radio com;
        // Drain each transmission before the next one to avoid queue eviction.
        auto play=[&]() {
            while (com.active()) {
                cue::Block block;
                com.render(block);
                fwrite(block,sizeof(block),1,stdout);
            }
        };
        using radio::Call;
        com.say("ACA452",Call::Inbound); play();
        com.say("JBU624",Call::Hold); play();
        com.say("UAL385",Call::LowFuel); play();
        com.say("DAL790",Call::Heading,35); play();
        com.say("WJA217",Call::Takeoff); play();
        com.say("POE348",Call::Wait); play();
        com.say("AAL785",Call::Altitude,2500); play();
        com.say("FFT212",Call::Airborne); play();
        com.say("AFR831",Call::Mayday); play();
        com.alert(radio::Alert::Traffic); play();
        com.alert(radio::Alert::Runway); play();
        return 0;
    }
    Controls ui;
    ui.reset(argc>1 && strcmp(argv[1],"--close-pair")==0);
    if (argc>1 && strcmp(argv[1],"--shift")==0) ui.startDrill(Drill::Shift);
    if (argc>1 && strcmp(argv[1],"--home")==0) ui.home(true);
    unsigned ms,previous=0; int selected,x,y;
    std::vector<unsigned char> rgb8(Width*Height*3);
    while (scanf("%u%d%d%d",&ms,&selected,&x,&y)==4) {
        if (selected < -1 || selected>10 || ms<previous) return 1;
        // Run the same 10 ms mixer as I2S to time captions on the desktop.
        for (unsigned i=previous/10;ui.com.active() && i<ms/10;++i) {
            cue::Block block;
            ui.com.render(block);
        }
        ui.advance(ms-previous);
        previous=ms;
#if ATC_DEVELOPER_MODE
        if (selected>=9) screen.benchmarkPanel(selected==10);
        else
#endif
        if (selected>=FlightCount) screen.testPattern(selected-FlightCount,165888,7602176);
        else {
            if (!ui.inShift()) ui.selected=selected;
            ui.sample(x>=0,x,y,ms);
            selected=ui.selected;
            screen.paint(ui);
        }
        for (int i=0;i<Width*Height;++i) {
            rgb8[i*3]=(fb[i]>>11)*255/31;
            rgb8[i*3+1]=((fb[i]>>5)&63)*255/63;
            rgb8[i*3+2]=(fb[i]&31)*255/31;
        }
        printf("%d\n",selected);
        fwrite(rgb8.data(),1,rgb8.size(),stdout);
        fflush(stdout);
    }
}
