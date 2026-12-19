#pragma once
#include "Canvas.h"
#include "../simulation/Traffic.h"

namespace atc {
// Both arrays have FlightCount entries. Use the same boxes for drawing and taps.
void placeLabels(const Flight* flights, Box* labels, const Point* path=nullptr, int count=0,
                 const Point* hazard=nullptr);
} // namespace atc
