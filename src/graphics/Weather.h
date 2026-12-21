#pragma once
#include "Canvas.h"

namespace atc {
constexpr uint32_t ForecastMs=30000;
enum class WxRenderer { Cpp, Hybrid };

// A scan depends only on scenario time. The forecast and the live display
// at that future instant use exactly the same storm positions and intensity.
class Weather {
public:
    void update(uint32_t time,bool enabled,Damage& restore,int scenario=0);
    void compose(Color* frame,Box restored,WxRenderer renderer=WxRenderer::Cpp) const;
    static bool hasAssembly();
    // Orange and red returns at the nearest map pixel, even with WX hidden.
    static bool stormAt(Point p,uint32_t time,int scenario=0);
    // First clear scan at the pass, or the current time when already clear.
    static uint32_t passOpens(uint32_t time,int scenario);

private:
    static constexpr int Count=3;
    struct Cell {
        int x=0,y=0,growth=0;
        uint32_t tick=0;
    };
    static uint32_t scanTick(int id,uint32_t time);
    static Cell locate(int id,uint32_t tick,int left,int scenario);
    Cell cells[Count]{};
    bool visible=false;
    int sector=0;
};

// Run only while diagnostics has paused the simulation. Both destinations
// must be full-sized scratch frames, separate from the cached map.
struct WxBenchmark {
    enum class Status { Idle, Matched, Mismatch, NoMemory };
    static constexpr int Runs=6;
    WxRenderer selected=WxRenderer::Cpp;
    Status status=Status::Idle;
    uint32_t cppUs=0,hybridUs=0;
    void compare(WxRenderer requested,const Color* map,Color* frame,Color* scratch,
                 uint32_t (*clockUs)());
};
} // namespace atc
