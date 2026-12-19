#pragma once
#include "Canvas.h"
#include "../simulation/Traffic.h"

namespace atc {
// History is owned by a single radar session. Coordinates are the previous
// aircraft centres. The corresponding boxes are also the touch targets.
struct LabelTrack {
    const char* code=nullptr;
    int x=0,y=0;
    uint32_t ms=0;
};

struct LabelTarget {
    int id;
    const char* code;
    int x,y;
    int offsetX,offsetY;
};

void arrangeLabels(const LabelTarget* targets,int size,Box* labels,LabelTrack* tracks,
                   uint32_t ms,const Point* hazard,const Point* path=nullptr,int count=0,
                   bool lakeField=false);

// Both arrays have FlightCount entries. Use the same boxes for drawing and taps.
void placeLabels(const Flight* flights, Box* labels, const Point* path=nullptr, int count=0,
                 const Point* hazard=nullptr,LabelTrack* tracks=nullptr,uint32_t ms=0,
                 bool priorityFinal=false);
} // namespace atc
