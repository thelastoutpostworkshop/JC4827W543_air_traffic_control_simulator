#pragma once

#include "Cue.h"
#include <array>

namespace cue {
class Intro {
public:
    static constexpr int blocks = 500;  // Five seconds in 10 ms audio blocks
    static constexpr std::array onsets{0, 21, 216, 249, 354, 384};
    void start();
    bool active() const { return remaining > 0; }
    void stop() { stopping = true; }  // Release smoothly over the next block.
    void render(Block& out, int level = 3);

private:
    struct Oscillator { float x, y, level; };
    Oscillator voices[onsets.size()][24];
    float mono[frames];
    static constexpr int delay = 1493;
    int16_t echo[delay];
    int cursor;
    float reflection;
    void addSpace();
    int remaining = 0;
    bool stopping = false;
};
} // namespace cue
