#pragma once
#include "../audio/Wave.h"

class SPIClass;
namespace board {
constexpr int SdCS=10;
// Call once at boot with the embedded voices already in waves.
void loadVoicePack(SPIClass& card,const radio::Asset* assets,radio::Wave* waves,size_t count);
} // namespace board
