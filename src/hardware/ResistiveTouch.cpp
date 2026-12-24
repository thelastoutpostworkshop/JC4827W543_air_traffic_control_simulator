#include "../BuildConfig.h"
#if ATC_RESISTIVE
#include "../graphics/Canvas.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Preferences.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "ResistiveTouch.h"

namespace Resistive {
namespace {
constexpr uint32_t PollMs=5;
constexpr char Key[]="xpt-cal1";
XPT2046_Touchscreen panel(TouchCS); // Poll without a PENIRQ interrupt.
Calibration calibration;
Contact finger;
bool waitForLift=false;

bool sample() {
    const TS_Point p=panel.getPoint();
    return finger.sample({p.x,p.y},p.z);
}

// Startup only. A timeout or a bad set of targets keeps the previous map.
bool waitFor(bool pressed) {
    const uint32_t start=millis();
    int stable=0;
    while (millis()-start<12000) {
        delay(PollMs);
        if (sample()==pressed) {
            if (++stable>=(pressed?6:12)) return true;
        } else stable=0;
    }
    return false;
}

constexpr uint16_t Navy=atc::rgb(0x071827), Cyan=atc::rgb(0x40dcff);
void message(Arduino_GFX& lcd,const char* label) {
    lcd.fillScreen(Navy);
    lcd.setTextColor(Cyan);
    lcd.setTextSize(3);
    lcd.setCursor(50,97);
    lcd.print("Touch calibration");
    lcd.setTextColor(0xffff);
    lcd.setTextSize(2);
    lcd.setCursor(50,146);
    lcd.print(label);
}

bool calibrate(Arduino_GFX& lcd,Preferences& settings) {
    message(lcd,"Lift your finger to begin");
    if (!waitFor(false)) return false;
    Pair raw[4];
    for (int i=0;i<4;++i) {
        message(lcd,"Press the target and release");
        lcd.setCursor(50,177);
        lcd.print(i+1);
        lcd.print(" / 4");
        const auto& t=Targets[i];
        lcd.drawCircle(t.x,t.y,17,Cyan);
        lcd.fillCircle(t.x,t.y,6,0xffff);
        if (!waitFor(true)) return false;
        raw[i]=finger.point;
        Serial.printf("[touch] target=%d raw=%d,%d\n",i+1,raw[i].x,raw[i].y);
        lcd.fillCircle(t.x,t.y,17,Cyan);
        if (!waitFor(false)) return false;
    }
    if (!calibration.fit(raw)) return false;
    const bool saved=settings.putBytes(Key,&calibration,sizeof(calibration))==sizeof(calibration);
    message(lcd,saved ? "Calibration saved" : "Calibrated for this session");
    Serial.println(saved ? "[touch] calibration saved" : "[touch] calibration not saved");
    return true;
}
} // namespace

bool begin(Arduino_GFX& lcd,SPIClass& bus) {
    if (!panel.begin(bus)) return false;
    panel.setRotation(1);
    Preferences settings;
    if (settings.begin("tower-touch",false) && settings.getBytesLength(Key)==sizeof(Calibration)) {
        Calibration stored;
        if (settings.getBytes(Key,&stored,sizeof(stored))==sizeof(stored) && stored.valid())
            calibration=stored;
    }
    Serial.printf("[touch] XPT2046 HSPI CS=38 x=%d..%d y=%d..%d swap=%u\n",
                  calibration.left,calibration.right,calibration.top,calibration.bottom,
                  unsigned(calibration.swapped));
    // Hold the screen through reset to calibrate. Normal startup takes two polls.
    sample();
    delay(PollMs);
    const uint32_t start=millis();
    while (sample()) {
        if (millis()-start>=700) {
            if (!calibrate(lcd,settings)) {
                message(lcd,"Cancelled. Keeping prior map.");
                Serial.println("[touch] calibration cancelled");
            }
            delay(850);
            waitForLift=true;
            break;
        }
        delay(PollMs);
    }
    settings.end();
    return true;
}

bool read(int& x,int& y) {
    static uint32_t lastPoll=0;
    static bool down=false;
    const uint32_t now=millis();
    if (now-lastPoll>=PollMs) {
        lastPoll=now;
        down=sample();
        if (!down) waitForLift=false;
    }
    if (!down || waitForLift) return false;
    const auto hit=calibration.map(finger.point);
    x=hit.x;
    y=hit.y;
    return true;
}
} // namespace Resistive
#endif
