#pragma once
#include "../BuildConfig.h"

#include <stdint.h>
namespace radio { class Radio; }

namespace board {

// Both display and touch are required. Captions still work without audio.
bool begin(radio::Radio& radio);
void startupError(const char* title,const char* hint);

// Pixels starts at the first requested row, in native RGB565, 480 pixels per row.
void present(uint16_t *pixels, int y, int rows);
void presentTileRun(const uint16_t* frame, int x, int y, int w, int h, bool fast=false);
#if ATC_DEVELOPER_MODE
// Verify packed wire bytes against the original pixels without writing the panel.
bool checkTransfer(const uint16_t* frame, int x, int y, int w, int h);
#endif

// Returns the current contact state. Coordinates are valid while down.
bool touch(int &x, int &y);

// All sounds share the nonblocking I2S stream.
void startIntro();
void stopIntro();
void acknowledge();
void testSpeaker();
void service();

}  // namespace board
