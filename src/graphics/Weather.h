#pragma once
#include "Canvas.h"

namespace atc {
constexpr uint32_t ForecastMs=30000;

// A scan depends only on scenario time. The forecast and the live display
// at that future instant use exactly the same storm positions and intensity.
class Weather {
public:
    void update(uint32_t time,bool enabled,Damage& restore);
    void compose(Color* frame,Box restored) const;

private:
    static constexpr int Count=3;
    struct Cell {
        int x=0,y=0,growth=0;
        uint32_t tick=0;
    };
    Cell cells[Count]{};
    bool visible=false;
};
} // namespace atc
