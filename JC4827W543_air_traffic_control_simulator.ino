#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <TAMC_GT911.h>
#include "src/hardware/Board.h"
#include "src/RadarApp.h"

atc::RadarApp radar;

void setup() {
  Serial.begin(115200);
  radar.begin();
}

void loop() {
  radar.update();
}
