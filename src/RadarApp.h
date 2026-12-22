#pragma once
#include "graphics/Screen.h"

namespace atc {
class RadarApp {
public:
    void begin();
    void update();

private:
    void refresh(bool controls, bool hintOnly=false);
    void testTap(int x,int y);
    void resumeRadar();
#if ATC_DEVELOPER_MODE
    void runBenchmark(Benchmarks::Test test,bool fast);
    void runTileBenchmark(TileMode mode);
#endif
    void showTest();
    void resetStats(uint32_t now);
    void logStats(uint32_t now);

    Screen screen_{nullptr,nullptr};
    TileHistory history_;
    Controls ui_;
    bool ready_=false, wasDown_=false, armingTest_=false;
    bool ignoreContact_=false;
#if ATC_DEVELOPER_MODE
    bool closePair_=false;
    enum class Diagnostics { Touch, Renderers, Updates };
    Diagnostics page_=Diagnostics::Touch;
#endif
    int target_=-1;
    uint32_t lastMs_=0, drawnMs_=0, pressedMs_=0, nextFrameUs_=0;
    uint32_t statsMs_=0, frames_=0, maxFrameUs_=0, totalFrameUs_=0, paintUs_=0;
    uint32_t queuedTiles_=0, sentTiles_=0;
};
} // namespace atc
