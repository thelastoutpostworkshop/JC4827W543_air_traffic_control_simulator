#pragma once

#include <stdint.h>
namespace radio { class Radio; }

namespace board {

// Start after Serial. Only a display failure prevents the demo from running.
bool begin(radio::Radio& radio);

// Pixels starts at the first requested row, in native RGB565, 480 pixels per row.
void present(uint16_t *pixels, int y, int rows);
void presentTileRun(const uint16_t* frame, int x, int y, int w, int h);

// Returns the current contact state. Coordinates are valid while down.
bool touch(int &x, int &y);

// Queue the short radio cue or a longer speaker check. Neither waits for I2S.
void acknowledge();
void testSpeaker();
void service();

}  // namespace board
