#include "RadarApp.h"
#include "hardware/Board.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

namespace atc {
namespace {
constexpr uint32_t FrameUs=1000000/30;
constexpr size_t BytesPerRow=Width*sizeof(Color);

Color* allocateFrame() {
    return static_cast<Color*>(heap_caps_aligned_alloc(16,BytesPerRow*Height,
                                                       MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
}
}

void RadarApp::begin() {
    const uint32_t waiting=millis();
    while (!Serial && millis()-waiting<900) delay(10);
    Serial.println("\n[atc] Port Alder / Loop 1 / atc-jc4827w543");
    if (!board::begin()) return;
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
    // A closed serial capture must never stall the display on USB backpressure.
    Serial.setTxTimeoutMs(0);
#endif
    screen_.frame=allocateFrame();
    screen_.map=allocateFrame();
    if (!screen_.frame || !screen_.map) {
        Serial.println("[atc] Frame allocation failed. Check OPI PSRAM in the build profile.");
        return;
    }
    screen_.begin();
    // Open in mid-approach, when all three labels are well separated.
    startMs_=millis()-12000;
    refresh(12000,true);
    statsMs_=millis();
    nextFrameUs_=micros()+FrameUs;
    ready_=true;
    board::acknowledge(); // One ready chime lets us check sound without a touch.
    Serial.println("[atc] Demo ready. Hold Port Alder for 1.5 s for touch and audio checks.");
}

void RadarApp::refresh(uint32_t elapsed, bool force) {
    uint32_t start=micros();
    const Scene now(elapsed);
    bool header=force || elapsed/1000!=drawnMs_/1000;
    bool footer=force;
    if (selected_>=0 && !force) {
        const Scene previous(drawnMs_);
        const Flight& a=now.flights[selected_];
        const Flight& b=previous.flights[selected_];
        footer=a.altitudeFt!=b.altitudeFt || a.speedKt!=b.speedKt || a.heading()!=b.heading();
    }
    screen_.paint(now,selected_,header,footer);
    screen_.changed.visit([&](Box b) {
        board::presentTileRun(screen_.frame,b.x,b.y,b.w,b.h);
    });
    drawnMs_=elapsed;
    uint32_t cost=micros()-start;
    totalFrameUs_+=cost;
    if (cost>maxFrameUs_) maxFrameUs_=cost;
    ++frames_;
}

void RadarApp::showTest() {
    screen_.testPattern(target_,ESP.getFreeHeap(),ESP.getFreePsram());
    board::present(screen_.frame,0,Height);
}

void RadarApp::handleTap(int x,int y) {
    const uint32_t detected=micros();
    if (target_>=0) {
        if (SpeakerButton.contains(x,y)) {
            board::testSpeaker();
        } else if (BackButton.contains(x,y)) {
            target_=-1;
            refresh(millis()-startMs_,true);
            Serial.println("[test] Back to radar");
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
        return;
    }
    if (y<MapTop) {
        armingTest_=x<135;
        pressedMs_=millis();
        return;
    }
    // Hit-test the last image sent to the display. No position prediction.
    Scene visible(drawnMs_);
    selected_=visible.hit(x,y,selected_);
    if (selected_>=0) board::acknowledge();
    refresh(millis()-startMs_,true);
    const uint32_t latency=micros()-detected;
    Serial.printf("[touch] x=%d y=%d selected=%s update=%lu us\n",x,y,
                  selected_>=0?visible.flights[selected_].callsign:"none",(unsigned long)latency);
    nextFrameUs_=detected+FrameUs;
}

void RadarApp::logStats(uint32_t now) {
    const uint32_t interval=now-statsMs_;
    if (interval<3000) return;
    if (target_>=0) {
        Serial.printf("[test] targets passed %d/5\n",target_);
    } else if (frames_) {
        const Scene current(drawnMs_);
        Serial.printf("[atc] cycle=%lu time=%lu ms flight=%s fps=%.1f draw+send=%.1f ms max=%.1f ms heap=%lu psram=%lu\n",
            (unsigned long)(drawnMs_/DemoPeriodMs),(unsigned long)(drawnMs_%DemoPeriodMs),
            selected_<0?"none":current.flights[selected_].callsign,
            1000.0f*frames_/interval,0.001f*totalFrameUs_/frames_,0.001f*maxFrameUs_,
            (unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
    }
    statsMs_=now;
    frames_=totalFrameUs_=maxFrameUs_=0;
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
    if (down && !wasDown_) handleTap(x,y);
    if (!down || x>=135 || y>=MapTop) armingTest_=false;
    if (armingTest_ && millis()-pressedMs_>=1500) {
        armingTest_=false;
        target_=0;
        board::acknowledge();
        showTest();
        Serial.println("[test] Touch the highlighted targets in order.");
    }
    wasDown_=down;
    const uint32_t now=micros();
    if (target_<0 && int32_t(now-nextFrameUs_)>=0) {
        nextFrameUs_+=FrameUs;
        if (int32_t(now-nextFrameUs_)>=0) nextFrameUs_=now+FrameUs;
        refresh(millis()-startMs_,false);
    }
    logStats(millis());
    delay(1);
}
} // namespace atc
