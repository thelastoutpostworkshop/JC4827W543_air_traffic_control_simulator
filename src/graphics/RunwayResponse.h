#pragma once
#include "Canvas.h"

namespace atc {
// Elapsed milliseconds since runway 07 closed for inspection.
void runwayResponse(Canvas& g,uint32_t sinceClosure);
} // namespace atc
