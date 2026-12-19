#pragma once
#include "graphics/Screen.h"

namespace atc {
class RadarApp {
public:
    void begin();
    void update();

private:
    void refresh(uint32_t elapsed, bool force);
    void handleTap(int x,int y);
    void showTest();
    void logStats(uint32_t now);

    Screen screen_{nullptr,nullptr};
    bool ready_=false, wasDown_=false, armingTest_=false;
    int selected_=-1, target_=-1;
    uint32_t startMs_=0, drawnMs_=0, pressedMs_=0, nextFrameUs_=0;
    uint32_t statsMs_=0, frames_=0, maxFrameUs_=0, totalFrameUs_=0;
};
} // namespace atc
