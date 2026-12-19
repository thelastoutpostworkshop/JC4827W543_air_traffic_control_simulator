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
    // Orange and red returns at the nearest map pixel, even with WX hidden.
    static bool stormAt(Point p,uint32_t time);

private:
    static constexpr int Count=3;
    struct Cell {
        int x=0,y=0,growth=0;
        uint32_t tick=0;
    };
    static uint32_t scanTick(int id,uint32_t time);
    static Cell locate(int id,uint32_t tick,int left);
    Cell cells[Count]{};
    bool visible=false;
};
} // namespace atc
