#include "RadarApp.h"
#include "Version.h"
#include "hardware/Board.h"
#include "hardware/Logbook.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_random.h>

namespace atc {
namespace {
constexpr uint32_t FrameUs=1000000/30;
constexpr size_t BytesPerRow=Width*sizeof(Color);
constexpr const char* tileNames[]={"all","C++","ASM"};

#if ATC_DEVELOPER_MODE
uint32_t benchmarkClock() { return micros(); }
#endif

Color* allocateFrame() {
    return static_cast<Color*>(heap_caps_aligned_alloc(16,BytesPerRow*Height,
                                                       MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
}
}

void RadarApp::begin() {
    const uint32_t waiting=millis();
    while (!Serial && millis()-waiting<900) delay(10);
    Serial.println("\n[atc] Tower Control / " ATC_VERSION " / " ATC_BUILD_PROFILE);
    ui_.randomState=esp_random();
    ui_.soundOK=logbook::loadSound(ui_.com.volume,ui_.com.muted);
    Serial.printf("[sound] load=%s volume=%d muted=%d\n",ui_.soundOK?"ok":"failed",
                  ui_.com.volume,int(ui_.com.muted));
    if (!board::begin(ui_.com)) return;
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
    // A closed serial capture must never stall the display on USB backpressure.
    Serial.setTxTimeoutMs(0);
#endif
    screen_.frame=allocateFrame();
    screen_.map=allocateFrame();
    if (!screen_.frame || !screen_.map) {
        Serial.println("[atc] Frame allocation failed. Check OPI PSRAM in the build profile.");
        board::startupError("Frame memory unavailable","Enable OPI PSRAM and restart.");
        return;
    }
    history_.pixels=allocateFrame();
    if (!history_.pixels) {
#if ATC_DEVELOPER_MODE
        screen_.bench.tiles.mode=TileMode::All;
        screen_.bench.tiles.status=Benchmarks::Status::NoMemory;
#endif
        Serial.println("[tiles] No history buffer. Sending all queued tiles.");
    }
    ui_.storageOK=logbook::load(ui_.career);
    ui_.choice=ui_.career.last;
    ui_.home(true);
    const auto& c=ui_.career;
    Serial.printf("[career] load=%s shifts=%lu last=%d best=%d,%d,%d,%d stars=%d rank=%s\n",
        ui_.storageOK?"ok":"failed",(unsigned long)c.shifts,c.last,c.best[0],c.best[1],
        c.best[2],c.best[3],c.total(),c.rank());
    // Home builds its own sky cache. Defer the first radar map until play.
    refresh(true);
    board::startIntro();
    lastMs_=millis();
    resetStats(lastMs_);
    nextFrameUs_=micros()+FrameUs;
    ready_=true;
    Serial.println("[atc] Tower online. Select an airport and shift, or tap Practice for drills.");
}

void RadarApp::refresh(bool controls, bool hintOnly) {
    const uint32_t start=micros(), elapsed=ui_.elapsed();
    screen_.paint(ui_,elapsed/1000!=drawnMs_/1000,controls,hintOnly);
    paintUs_+=micros()-start;
    const auto modes=screen_.renderModes();
    const auto sent=history_.present(screen_.frame,screen_.changed,modes.tiles,
                                     modes.packed,board::presentTileRun);
    queuedTiles_+=screen_.changed.count();
    sentTiles_+=sent.count();
    drawnMs_=elapsed;
    uint32_t cost=micros()-start;
    totalFrameUs_+=cost;
    if (cost>maxFrameUs_) maxFrameUs_=cost;
    ++frames_;
}

void RadarApp::showTest() {
    // Diagnostics bypasses the tile sender and may borrow the history buffer.
    history_.invalidate();
#if ATC_DEVELOPER_MODE
    if (page_==Diagnostics::Touch)
        screen_.testPattern(target_,ESP.getFreeHeap(),ESP.getFreePsram(),closePair_,ui_.inShift());
    else screen_.benchmarkPanel(page_==Diagnostics::Updates);
#else
    screen_.testPattern(target_,ESP.getFreeHeap(),ESP.getFreePsram());
#endif
    board::present(screen_.frame,0,Height);
}

#if ATC_DEVELOPER_MODE
void RadarApp::runTileBenchmark(TileMode mode) {
    if (!Weather::hasAssembly()) return;
    auto& bench=screen_.bench;
    bench.compareTiles(mode,screen_.frame,history_,benchmarkClock,board::presentTileRun);
    const auto& t=bench.tiles;
    if (t.status==Benchmarks::Status::Matched) {
        Serial.printf("[tile-bench] runs=%d all_us=%lu cpp_us=%lu asm_us=%lu sent=%u/%u mask=match tx=%s selected=%s\n",
            bench.Runs,(unsigned long)t.us[0],(unsigned long)t.us[1],(unsigned long)t.us[2],t.sent,t.total,
            bench.rows[Benchmarks::Display].fast?"packed":"standard",tileNames[int(t.mode)]);
    } else {
        Serial.printf("[tile-bench] error=%s selected=all\n",
            t.status==Benchmarks::Status::NoMemory?"low-psram":"mask-mismatch");
    }
    showTest();
}

void RadarApp::runBenchmark(Benchmarks::Test test,bool fast) {
    if (!Weather::hasAssembly()) return;
    auto& bench=screen_.bench;
    const bool display=test==Benchmarks::Display;
    const bool restore=test==Benchmarks::Restore;
    const bool wasFast=bench.rows[test].fast;
    if (display) {
        bench.compareDisplay(fast,screen_.frame,benchmarkClock,board::checkTransfer,board::presentTileRun);
    } else {
        Color* scratch=history_.pixels?history_.pixels:allocateFrame();
        bench.compare(test,fast,screen_.map,screen_.frame,scratch,benchmarkClock);
        if (scratch && scratch!=history_.pixels) heap_caps_free(scratch);
    }
    constexpr const char* names[]={"wx","gfx","text","display","restore"};
    const auto& result=bench.rows[test];
    // A timing is only meaningful for the renderer used while measuring it.
    if (result.fast!=wasFast) {
        if (display && bench.tiles.status==Benchmarks::Status::Matched)
            bench.tiles={bench.tiles.mode};
        auto& map=bench.rows[Benchmarks::Restore];
        if (test==Benchmarks::WeatherScan && map.status==Benchmarks::Status::Matched)
            map={map.fast};
    }
    if (result.status==Benchmarks::Status::Matched) {
        if (display)
            Serial.printf("[display-bench] runs=%d standard_us=%lu packed_us=%lu bytes=match selected=%s\n",
                bench.Runs,(unsigned long)result.baseUs,(unsigned long)result.fastUs,result.fast?"packed":"standard");
        else if (restore)
            Serial.printf("[restore-bench] runs=%d separate_us=%lu combined_us=%lu pixels=match renderer=%s selected=%s\n",
                bench.Runs,(unsigned long)result.baseUs,(unsigned long)result.fastUs,
                bench.rows[Benchmarks::WeatherScan].fast?"ASM":"C++",result.fast?"combined":"separate");
        else
            Serial.printf("[%s-bench] runs=%d cpp_us=%lu asm_us=%lu pixels=match selected=%s\n",
                names[test],bench.Runs,(unsigned long)result.baseUs,(unsigned long)result.fastUs,result.fast?"ASM":"C++");
    } else {
        Serial.printf("[%s-bench] error=%s selected=%s\n",names[test],
            result.status==Benchmarks::Status::NoMemory?"low-psram":display?"byte-mismatch":"draw-mismatch",
            display?"standard":restore?"separate":"C++");
    }
    showTest();
}

#endif

void RadarApp::resumeRadar() {
    target_=-1;
    ignoreContact_=true;
    refresh(true);
    lastMs_=millis();
    resetStats(lastMs_);
    nextFrameUs_=micros()+FrameUs;
    Serial.println("[test] Back to radar");
}

void RadarApp::testTap(int x,int y) {
#if ATC_DEVELOPER_MODE
    if (page_!=Diagnostics::Touch) {
        if (TouchButton.contains(x,y)) {
            page_=Diagnostics::Touch;
            showTest();
            return;
        }
        if (BenchPageButton.contains(x,y)) {
            page_=page_==Diagnostics::Renderers?Diagnostics::Updates:Diagnostics::Renderers;
            showTest();
            return;
        }
        if (page_==Diagnostics::Updates) {
            for (int i=0;i<3;++i) {
                if (tileChoice(i).contains(x,y)) {
                    runTileBenchmark(TileMode(i));
                    return;
                }
            }
            const bool fused=restoreChoice(true).contains(x,y);
            if (fused || restoreChoice(false).contains(x,y)) {
                runBenchmark(Benchmarks::Restore,fused);
                return;
            }
        } else for (int i=0;i<=Benchmarks::Display;++i) {
            const bool fast=benchChoice(i,true).contains(x,y);
            if (fast || benchChoice(i,false).contains(x,y)) {
                runBenchmark(Benchmarks::Test(i),fast);
                return;
            }
        }
        if (ResumeButton.contains(x,y)) {
            page_=Diagnostics::Touch;
            resumeRadar();
        }
        return;
    }
    if (BenchButton.contains(x,y)) {
        page_=Diagnostics::Renderers;
        showTest();
        return;
    }
    if (!ui_.inShift() && PairButton.contains(x,y)) {
        closePair_=!closePair_;
        ui_.reset(closePair_);
        Serial.println(closePair_?"[test] 20 px pair":"[test] Normal traffic");
        resumeRadar();
        return;
    }
#endif
    if (SpeakerButton.contains(x,y)) {
        board::testSpeaker();
    } else if (BackButton.contains(x,y)) {
        resumeRadar();
    } else if (target_<5) {
        const int dx=x-int(Targets[target_].x),dy=y-int(Targets[target_].y);
        const bool hit=dx*dx+dy*dy<=23*23;
        Serial.printf("[test] target=%d x=%d y=%d dx=%d dy=%d %s\n",
                      target_+1,x,y,dx,dy,hit?"PASS":"MISS");
        if (hit) {
            ++target_;
            board::acknowledge();
            showTest();
            if (target_==5) Serial.println("[test] All five targets passed");
        }
    }
}

void RadarApp::resetStats(uint32_t now) {
    statsMs_=now;
    frames_=totalFrameUs_=maxFrameUs_=paintUs_=0;
    queuedTiles_=sentTiles_=0;
}

void RadarApp::logStats(uint32_t now) {
    const uint32_t interval=now-statsMs_;
    if (interval<3000) return;
    if (target_>=0) {
        Serial.printf("[test] targets passed %d/5\n",target_);
    } else if (ui_.page!=Page::Radar) {
        Serial.printf("[menu] %s %s %s best=%d stars=%d shifts=%lu saved=%d heap=%lu psram=%lu draw+send=%.1f ms max=%.1f ms\n",
            ui_.page==Page::Home?"Home":ui_.page==Page::About?"About":
            ui_.page==Page::Help?"Help":"Career",
            airportName(ui_.choice),shiftName(ui_.choice),
            ui_.career.best[ui_.choice],ui_.career.total(),(unsigned long)ui_.career.shifts,
            int(ui_.storageOK),(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram(),
            frames_?0.001f*totalFrameUs_/frames_:0.f,0.001f*maxFrameUs_);
    } else if (frames_) {
        const Flight* f=ui_.selected<0?nullptr:&ui_.traffic.flights[ui_.selected];
        const auto modes=screen_.renderModes();
        Serial.printf("[atc] time=%lu ms flight=%s hdg=%d alt=%d spd=%d fps=%.1f draw+send=%.1f ms max=%.1f ms heap=%lu psram=%lu wx=%s renderer=%s paint=%.2f ms send=%.2f ms gfx=%s text=%s tx=%s tiles=%s sent=%lu/%lu restore=%s\n",
            (unsigned long)drawnMs_,f?f->callsign:"none",f?f->heading():0,f?f->altitudeFt:0,f?f->speedKt:0,
            1000.0f*frames_/interval,0.001f*totalFrameUs_/frames_,0.001f*maxFrameUs_,
            (unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram(),
            !ui_.weather?"off":ui_.weatherAhead?"+30s":"live",
            modes.weather==WxRenderer::Hybrid?"ASM":"C++",
            0.001f*paintUs_/frames_,0.001f*(totalFrameUs_-paintUs_)/frames_,
            modes.canvas.graphics?"ASM":"C++",modes.canvas.text?"ASM":"C++",
            modes.packed?"packed":"standard",tileNames[int(history_.pixels?modes.tiles:TileMode::All)],
            (unsigned long)sentTiles_,(unsigned long)queuedTiles_,modes.combined?"combined":"separate");
        if (ui_.inShift()) {
            const auto& s=ui_.shift;
            const int busy=s.occupant();
            Serial.printf("[shift] %s %s=%s passWait=%lus focus=%s completed=%d/7 delay=%ds conflicts=%d score=%d\n",
                s.finished()?"report":ui_.watching?"replay":"live",s.runway(),busy<0?"open":s.booking(busy).code,
                (unsigned long)((s.passWait()+999)/1000),
                s.focus<0?"none":s.booking(s.focus).code,s.completed,s.delaySeconds,s.conflicts,s.score());
        } else {
            const Flight& a=ui_.traffic.flights[Arrival];
            const Flight& d=ui_.traffic.flights[Departure];
            if (ui_.diverting()) {
                const auto& drill=ui_.diversion;
                const auto& risk=drill.risk;
                if (ui_.mayday())
                    Serial.printf("[mayday] priority=%d AFR831=%s inspection=%d\n",int(ui_.traffic.priorityCleared),
                        ui_.traffic.flights[Overflight].phase(),int(ui_.traffic.inspecting()));
                Serial.printf("[divert] %s bay=%d risk=%s eta=%ds\n",drill.title(),
                    int(drill.captured),!risk.active()?"clear":risk.kind==Outcome::Storm?"storm":"terrain",risk.seconds);
            }
            const int busy=ui_.traffic.occupant();
            Serial.printf("[rwy] 07 %s | %s %s %ds | %s %s %ds\n",
                ui_.traffic.inspecting()?"CLOSED":busy<0?"OPEN":ui_.traffic.flights[busy].callsign,
                a.callsign,a.phase(),a.secondsLeft(),d.callsign,d.phase(),d.secondsLeft());
        }
    }
    resetStats(now);
}

void RadarApp::update() {
    if (!ready_) {
        Serial.println("[atc] Startup incomplete. Check the startup diagnostics.");
        delay(3000);
        return;
    }
    board::service();
    int x=0,y=0;
    const bool down=board::touch(x,y);
    const uint32_t now=millis(), detected=micros();
    const bool pressed=down && !wasDown_;
    if (!down) ignoreContact_=false;
    if (target_>=0) {
        if (pressed) testTap(x,y);
    } else {
        if (pressed) {
            if (ui_.page==Page::Home) board::stopIntro();
            armingTest_=ui_.page==Page::Radar && !ui_.watching && !ui_.lesson &&
                        !ui_.result.finished() && !ui_.shiftPaused() && x<135 && y<MapTop &&
                        !(ui_.inShift() && ui_.shift.finished());
            pressedMs_=now;
        }
        if (!down || x>=135 || y>=MapTop) armingTest_=false;
        if (armingTest_ && now-pressedMs_>=1500) {
            armingTest_=false;
            target_=0;
            ui_.cancel();
            ui_.com.clear();
            ui_.com.lake=ui_.inShift() && ui_.shift.atLake();
            board::acknowledge();
            showTest();
            Serial.println("[test] Touch the highlighted targets in order.");
        } else if (int32_t(detected-nextFrameUs_)>=0 || down!=wasDown_) {
            // Split elapsed time at contact boundaries so a new command
            // never gets applied to the time before the touch.
            const Flight* selected=ui_.selected<0 ? nullptr : &ui_.traffic.flights[ui_.selected];
            const bool returning=selected && selected->returning;
            const Conflict before=ui_.conflict;
            const bool weather=ui_.weather,ahead=ui_.weatherAhead;
            const bool wasFinished=ui_.result.finished() || (ui_.inShift() && ui_.shift.finished());
            const bool barChanged=ui_.advance(now-lastMs_);
            lastMs_=now;
            if (!wasFinished && (ui_.result.finished() || (ui_.inShift() && ui_.shift.finished()))) {
                if (down) ignoreContact_=true;
                armingTest_=false;
                if (ui_.result.finished()) Serial.printf("[drill] %s %s after %lu ms\n",
                    ui_.result.success()?"PASS":"FAIL",ui_.result.title(),(unsigned long)ui_.elapsed());
            }
            if (ui_.savePending) {
                ui_.savePending=false;
                ui_.storageOK=logbook::save(ui_.career);
                Serial.printf("[career] save=%s shifts=%lu best=%d stars=%d rank=%s orders=%d\n",
                    ui_.storageOK?"verified":"failed",(unsigned long)ui_.career.shifts,
                    ui_.shift.seed?ui_.career.randomBest[ui_.choice]:ui_.career.best[ui_.choice],
                    ui_.career.total(),ui_.career.rank(),ui_.recording.count);
            }
            const int volume=ui_.com.volume;
            const bool muted=ui_.com.muted;
            Action action=ignoreContact_?Action::None:ui_.sample(down,x,y,now);
            if (volume!=ui_.com.volume || muted!=ui_.com.muted) {
                ui_.soundOK=logbook::saveSound(ui_.com.volume,ui_.com.muted);
                if (!ui_.soundOK) Serial.println("[sound] Preferences write failed");
            }
            if (action==Action::Intro) board::startIntro();
            if (action==Action::Selected || action==Action::Issued || action==Action::Cleared ||
                action==Action::ShiftOrder || action==Action::Menu || action==Action::Playback)
                board::acknowledge();
            if (int32_t(detected-nextFrameUs_)>=0 || action!=Action::None || barChanged) {
                if (int32_t(detected-nextFrameUs_)>=0) nextFrameUs_+=FrameUs;
                else nextFrameUs_=detected+FrameUs;
                if (int32_t(detected-nextFrameUs_)>=0) nextFrameUs_=detected+FrameUs;
                // A normal turn changes only the live heading under the callsign.
                const bool hintOnly=action==Action::None && selected && !ui_.runwayChanged &&
                                    returning==selected->returning;
                refresh(barChanged || action!=Action::None,hintOnly);
                if (action==Action::Drill || action==Action::Playback) {
                    // Changing the airport can rebuild the cached map. The
                    // first clearance window starts when the radar is visible.
                    lastMs_=millis();
                    resetStats(lastMs_);
                    nextFrameUs_=micros()+FrameUs;
                }
            }
            if (weather!=ui_.weather || ahead!=ui_.weatherAhead)
                Serial.printf("[wx] %s at %lu ms update=%lu us\n",
                    !ui_.weather?"off":ui_.weatherAhead?"+30s":"live",
                    (unsigned long)ui_.elapsed(),(unsigned long)(micros()-detected));
            if (action==Action::Drill) {
#if ATC_DEVELOPER_MODE
                closePair_=false;
#endif
                if (ui_.inShift())
                    Serial.printf("[shift] %s %s seed=%lu guided=%d\n",airportName(ui_.shift.scenario),
                        shiftName(ui_.shift.scenario),(unsigned long)ui_.shift.seed,int(ui_.lesson!=0));
                Serial.printf("[drill] %s muted=%d\n",ui_.inShift()?"Shift":ui_.traffic.rush?"Runway":
                    ui_.drill==Drill::Crossing?"Crossing":ui_.mayday()?"Mayday":ui_.diverting()?"Divert":"Practice",int(ui_.com.muted));
            }
            if (action==Action::ShiftOrder) {
                const char* name=ui_.lastOrder==Order::Takeoff?"Take off":ui_.lastOrder==Order::Queue?"Queue":
                                 ui_.lastOrder==Order::Land?"Land":"Hold";
                Serial.printf("[shift] t=%lu %s %s conflicts=%d update=%lu us\n",
                    (unsigned long)ui_.shift.ms,ui_.shift.booking(ui_.ordered).code,name,ui_.shift.conflicts,
                    (unsigned long)(micros()-detected));
            }
            const Conflict& c=ui_.conflict;
            if (c.kind!=before.kind || c.urgent()!=before.urgent() || c.first!=before.first ||
                c.second!=before.second || (action==Action::Drill && c.active())) {
                if (c.active()) {
                    Serial.printf("[conflict] %s %s %s/%s eta=%lu gap=%lu at=%d,%d muted=%d\n",
                        c.kind==Risk::Traffic?"air":c.kind==Risk::Departure?"launch":"spacing",
                        c.urgent()?"urgent":"advisory",ui_.traffic.flights[c.first].callsign,
                        ui_.traffic.flights[c.second].callsign,(unsigned long)c.etaMs,
                        (unsigned long)c.gapMs,int(c.point.x),int(c.point.y),int(ui_.com.muted));
                } else Serial.println("[conflict] clear");
            }
            if (action==Action::Choose) Serial.printf("[touch] choose among %d flights\n",ui_.count);
            if (action==Action::Cleared) {
                const Flight& f=ui_.traffic.flights[ui_.selected];
                Serial.printf("[clear] %s %s phase=%s remaining=%lu ms update=%lu us\n",
                    f.callsign,commandName(ui_.lastClearance),f.phase(),
                    (unsigned long)f.remainingMs,(unsigned long)(micros()-detected));
            }
            if (action==Action::Selected || action==Action::Issued) {
                const Flight& f=ui_.traffic.flights[ui_.selected];
                Serial.printf("[%s] %s target hdg=%03d alt=%d spd=%d update=%lu us radio=%s queued=%d\n",
                    action==Action::Issued?"command":"select",f.callsign,f.targetHeading,
                    f.targetAltitude,f.targetSpeed,(unsigned long)(micros()-detected),
                    ui_.com.active()?ui_.com.callsign():"idle",ui_.com.pending());
            }
        }
    }
    wasDown_=down;
    logStats(millis());
    delay(1);
}
} // namespace atc
