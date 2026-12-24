#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "src/hardware/Board.h"
#if ATC_RESISTIVE
#include <XPT2046_Touchscreen.h>
#else
#include <TAMC_GT911.h>
#endif
#include "src/RadarApp.h"

atc::RadarApp radar;

void setup() {
  Serial.begin(115200);
  radar.begin();
}

void loop() {
  radar.update();
}
