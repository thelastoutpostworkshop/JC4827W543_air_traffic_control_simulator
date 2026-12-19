#pragma once

#include <stdint.h>

namespace board {

// Start after Serial. Only a display failure prevents the demo from running.
bool begin();

// Pixels starts at the first requested row, in native RGB565, 480 pixels per row.
void present(uint16_t *pixels, int y, int rows);
void presentTileRun(const uint16_t* frame, int x, int y, int w, int h);

// Returns the current contact state. Coordinates are valid while down.
bool touch(int &x, int &y);

// Queue a quiet radio chirp. Call service() each loop to finish partial writes.
void acknowledge();
void service();

}  // namespace board
