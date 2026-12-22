#include "../src/graphics/Screen.h"
#include "../src/graphics/ShiftReport.h"
#include "../src/graphics/Weather.h"
#include <algorithm>
#include <cassert>
#include <vector>

using namespace atc;

namespace {
using Pixels=std::vector<Color>;
constexpr int First=Width*MapTop, End=Width*MapBottom;

// Desktop uses the portable model of the Xtensa pair loop. Compare every
// pixel, including the surrounding map on odd and one-pixel tile runs.
void compareRenderers() {
    Pixels map(Width*Height);
    for (unsigned i=0;i<map.size();++i) map[i]=Color(i*40507u);
    Pixels cpp=map,hybrid=map;
    Weather w;
    Damage restore;
    for (int scenario=0;scenario<4;++scenario) {
        for (uint32_t time=0;time<260000;time+=2741) {
            w.update(time,true,restore,scenario);
            auto compare=[&](Box b) {
                w.compose(cpp.data(),b);
                w.compose(hybrid.data(),b,WxRenderer::Hybrid);
                assert(cpp==hybrid);
            };
            compare({0,0,Width,Height});
            compare({1,31,477,187});
            compare({97,91,1,70});
            compare({98,108,5,4});
            restore.visit(compare);
            restore=Damage{};
        }
    }
    w.update(0,false,restore);
    hybrid=map;
    w.compose(hybrid.data(),{0,0,Width,Height},WxRenderer::Hybrid);
    assert(hybrid==map);
}

void compareRestoration() {
    Pixels map(Width*Height),stale(map.size());
    for (unsigned i=0;i<map.size();++i) {
        map[i]=Color(i*49157u+i/Width);
        stale[i]=Color(~map[i]);
    }
    const Pixels original=map;
    Pixels reference,expected,actual;
    Weather weather;
    Damage damage;
    // Include overlapping Lake Haven cells, the compass fade, one-pixel
    // edges, partial tiles, and runs outside the radar or display.
    constexpr Box runs[]={{0,0,Width,Height},{-11,17,109,96},{97,107,9,5},
        {1,31,477,187},{320,160,80,16},{308,154,1,32},{315,174,53,9},
        {479,209,84,48},{-92,110,12,2},{2,MapBottom,160,16},{10,38,0,12}};
    for (int scenario=0;scenario<4;++scenario) {
        constexpr uint32_t hidden=240000;
        for (uint32_t time:{0u,390u,30000u,60000u,100000u,174000u,236000u,hidden}) {
            weather.update(time,time!=hidden,damage,scenario);
            reference=map;
            weather.compose(reference.data(),{0,0,Width,Height},WxRenderer::Cpp);
            for (Box b:runs) {
                expected=stale;
                for (int y=MapTop;y<MapBottom;++y)
                    for (int x=0;x<Width;++x)
                        if (b.contains(x,y)) expected[y*Width+x]=reference[y*Width+x];
                for (auto renderer:{WxRenderer::Cpp,WxRenderer::Hybrid}) {
                    for (bool fused:{false,true}) {
                        actual=stale;
                        weather.restore(actual.data(),map.data(),b,renderer,fused);
                        assert(actual==expected);
                    }
                }
            }
            assert(map==original);
        }
    }
}

#if ATC_DEVELOPER_MODE
void benchmarkControls() {
    Pixels map(Width*Height,rgb(0x294261)),frame(map.size()),scratch(map.size());
    Benchmarks suite;
    auto& bench=suite.rows[Benchmarks::WeatherScan];
    using Status=Benchmarks::Status;
    assert(bench.status==Status::Idle && !bench.fast);
    // Simulate timer wrap and a slow warm-up. Each measured pass costs 17 us.
    static unsigned ticks;
    auto now=[]() -> uint32_t {
        const auto i=ticks++;
        return i<4?i*1000:0xfffffff8u+(i-4)*17;
    };
    for (bool mode:{true,false}) {
        ticks=0;
        suite.compare(Benchmarks::WeatherScan,mode,map.data(),frame.data(),scratch.data(),now);
        assert(ticks==4*(suite.Runs+1));
        assert(bench.status==Status::Matched && bench.fast==mode);
        assert(bench.baseUs==17 && bench.fastUs==17 && frame==scratch && frame!=map);
    }
    assert(map==Pixels(map.size(),rgb(0x294261)));
    bench.fast=true;
    suite.compare(Benchmarks::WeatherScan,true,map.data(),frame.data(),nullptr,now);
    assert(bench.status==Status::NoMemory && !bench.fast);
    // Inject a changed pixel after the first pass to test the C++ fallback.
    static Color* damaged;
    damaged=scratch.data();
    ticks=0;
    suite.compare(Benchmarks::WeatherScan,true,map.data(),frame.data(),scratch.data(),[]() -> uint32_t {
        if (++ticks==2) damaged[0]^=1;
        return ticks;
    });
    assert(bench.status==Status::Mismatch && !bench.fast);
}
#endif

void stormCores() {
    Weather w;
    Damage restore;
    Pixels frame(Width*Height);
    for (uint32_t time:{0u,389u,390u,30000u,60000u,99500u,130000u,172000u}) {
        std::fill(frame.begin(),frame.end(),0);
        w.update(time,true,restore);
        w.compose(frame.data(),{0,0,Width,Height});
        for (int y=MapTop;y<MapBottom;++y) for (int x=0;x<Width;++x) {
            // Over black only orange and red have this much red relative
            // to green. RGB565 gives green six bits and red five.
            const Color pixel=frame[y*Width+x];
            const int red=pixel>>11,green=(pixel>>5)&63;
            const bool core=4*red>3*green;
            assert(Weather::stormAt({float(x),float(y)},time)==core);
        }
    }
    assert(!Weather::stormAt({242,121},30000));
    assert(Weather::stormAt({242,121},30000+ForecastMs));
    assert(!Weather::stormAt({242,121},90000));
    assert(!Weather::stormAt({242,10},60000));
}

void runwayCoverage() {
    // Isolate precipitation opacity from the underlying runway paint.
    // Over the storm core even a white base should lose most of its contrast.
    Weather weather;
    Damage restore;
    weather.update(60000,true,restore);
    Pixels black(Width*Height),white(Width*Height,rgb(0xffffff));
    const Box center{238,117,9,9};
    weather.compose(black.data(),center);
    weather.compose(white.data(),center);
    for (int y=center.y;y<center.y+center.h;++y) {
        for (int x=center.x;x<center.x+center.w;++x) {
            const int index=y*Width+x;
            const int contrast=((white[index]>>5)&63)-((black[index]>>5)&63);
            assert(contrast<32);
        }
    }
}

// A fresh display has no cached precipitation, old symbols or damage history.
Pixels snapshot(Controls ui) {
    Pixels frame(Width*Height),map(Width*Height);
    Screen screen{frame.data(),map.data()};
    screen.begin();
    screen.paint(ui);
    return frame;
}

Pixels withoutWeather(Controls ui,const Pixels& wet) {
    ui.weather=false;
    const auto dry=snapshot(ui);
    assert(!std::equal(wet.begin()+First,wet.begin()+End,dry.begin()+First));
    auto unchanged=[&](Box b) {
        // Check opaque interiors. Anti-aliased edges can pick up the map.
        for (int y=b.y+5;y<b.y+b.h-5;++y) {
            const int offset=y*Width+b.x;
            assert(std::equal(wet.begin()+offset+5,wet.begin()+offset+b.w-5,
                              dry.begin()+offset+5));
        }
    };
    if (ui.inShift()) {
        for (Box b:ui.shiftLabels) if (b.w) unchanged(b);
    } else {
        for (Box b:ui.labels) unchanged(b);
    }
    const Conflict& c=ui.inShift()?ui.shift.warning:ui.conflict;
    if (c.active()) unchanged({int(c.point.x)-9,int(c.point.y)-9,19,19});
    return dry;
}
} // namespace

void testWeather() {
    compareRenderers();
    compareRestoration();
#if ATC_DEVELOPER_MODE
    benchmarkControls();
#endif
    stormCores();
    runwayCoverage();
    Controls ui;
    Pixels frame(Width*Height),map(Width*Height),panel(Width*Height);
    Screen screen{frame.data(),map.data()};
    screen.begin();
#if ATC_DEVELOPER_MODE
    // Exercise hybrid partial redraws against fresh C++ reference frames.
    screen.bench.rows[Benchmarks::WeatherScan].fast=true;
    screen.bench.rows[Benchmarks::Restore].fast=true;
#endif
    uint32_t previous=0;
    auto draw=[&](bool bar) {
        screen.paint(ui,ui.elapsed()/1000!=previous/1000,bar);
        previous=ui.elapsed();
        screen.changed.visit([&](Box b) {
            for (int y=b.y;y<b.y+b.h;++y) {
                const int p=y*Width+b.x;
                std::copy_n(frame.begin()+p,b.w,panel.begin()+p);
            }
        });
        assert(panel==snapshot(ui));
    };
    auto tap=[&](int x,int y=246) {
        for (bool down:{true,false}) {
            const bool bar=ui.advance(0);
            const Action a=ui.sample(down,x,y,ui.elapsed());
            draw(bar || a!=Action::None);
        }
    };
    assert(ui.weather && !ui.weatherPanel);
    draw(true);
    tap(230,14);
    tap(245);
    assert(ui.weatherAhead && ui.elapsed()==0);
    // Freeze the aircraft and vary just the clock fed to the live layer.
    // Forecast mode should produce the same map without advancing traffic.
    Controls future=ui;
    future.weatherAhead=false;
    future.traffic.ms+=ForecastMs;
    const auto forecast=snapshot(future);
    assert(std::equal(panel.begin()+First,panel.begin()+End,forecast.begin()+First));
    tap(454);
    assert(!ui.weatherAhead && !ui.weatherPanel);

    ui.startDrill(Drill::Crossing);
    draw(true);
    const auto initial=panel;
    const auto clear=withoutWeather(ui,panel);
    for (uint32_t at:{33u,199u,250u,501u,999u,1000u,1131u,5345u,11450u,12000u})
        draw(ui.advance(at-ui.elapsed()));
    assert(ui.conflict.urgent());
    const auto later=withoutWeather(ui,panel);
    // Ignore aircraft, route changes and the countdown. The weather itself
    // must move even where the underlying map has stayed the same.
    int moved=0;
    for (int i=First;i<End;++i)
        if (clear[i]==later[i] && initial[i]!=panel[i]) ++moved;
    assert(moved>0);
    Controls replay;
    replay.startDrill(Drill::Crossing);
    replay.advance(12000);
    // Compare the same label history. A single long step skips the small
    // avoidance moves made by the labels in the incremental render.
    Controls direct=ui;
    direct.traffic=replay.traffic;
    direct.conflict=replay.conflict;
    const auto jump=snapshot(direct);
    assert(std::equal(panel.begin()+First,panel.begin()+End,jump.begin()+First));

    tap(230,14);
    assert(ui.weatherPanel && !ui.weatherAhead);
    const auto live=panel;
    tap(245);
    assert(ui.weatherAhead && ui.elapsed()==12000);
    assert(!std::equal(panel.begin()+First,panel.begin()+End,live.begin()+First));
    tap(245);
    assert(!ui.weatherAhead && panel==live);
    tap(245);
    tap(360);
    assert(!ui.weather && !ui.weatherAhead && ui.weatherPanel && ui.conflict.urgent());
    tap(454);
    assert(!ui.weatherPanel);
    assert(std::equal(panel.begin()+First,panel.begin()+End,later.begin()+First));

    ui.startDrill(Drill::Runway);
    draw(true);
    assert(!ui.weather && ui.selected==Departure);
    tap(230,14);
    tap(360);
    assert(ui.weather && ui.weatherPanel);
    draw(ui.advance(2100));
    assert(ui.conflict.urgent() && ui.traffic.occupant()==-1);
    tap(245);
    assert(ui.weatherAhead);
    tap(230,14);
    assert(!ui.weatherPanel && !ui.weatherAhead);
    tap(360);
    assert(ui.traffic.occupant()==Departure && ui.conflict.kind==Risk::Spacing);
    withoutWeather(ui,panel);

    ui.startDrill(Drill::Shift);
    draw(true);
    tap(310);
    draw(ui.advance(5000));
    tap(310);
    draw(ui.advance(35000));
    tap(310);
    draw(ui.advance(12500));
    assert(ui.shift.warning.urgent() && ui.shift.focus==3);
    withoutWeather(ui,panel);
    tap(230,14);
    tap(360);
    assert(!ui.weather && ui.shift.flights[3].state==State::Ready);
    draw(ui.advance(ShiftMs));
    assert(screen.reportVisible && !ui.weatherPanel);
    tap(RetryShift.x+RetryShift.w/2,RetryShift.y+RetryShift.h/2);
    assert(ui.inShift() && ui.shift.ms==0 && !ui.weather && !screen.reportVisible);
}
