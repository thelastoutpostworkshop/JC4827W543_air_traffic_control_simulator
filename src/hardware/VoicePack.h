#pragma once
#include "../audio/Wave.h"

namespace board {
// Call once at boot with the embedded voices already in waves.
void loadVoicePack(const radio::Asset* assets,radio::Wave* waves,size_t count);
} // namespace board
