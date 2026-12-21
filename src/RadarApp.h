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
    void runBenchmark(Benchmarks::Test test,bool fast);
    void showTest();
    void resetStats(uint32_t now);
    void logStats(uint32_t now);

    Screen screen_{nullptr,nullptr};
    Controls ui_;
    bool ready_=false, wasDown_=false, armingTest_=false;
    bool closePair_=false, ignoreContact_=false, comparing_=false;
    int target_=-1;
    uint32_t lastMs_=0, drawnMs_=0, pressedMs_=0, nextFrameUs_=0;
    uint32_t statsMs_=0, frames_=0, maxFrameUs_=0, totalFrameUs_=0, paintUs_=0;
};
} // namespace atc
