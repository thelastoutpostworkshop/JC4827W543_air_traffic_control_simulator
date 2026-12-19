#pragma once

#include "Cue.h"

namespace cue {
class Intro {
public:
    static constexpr int blocks = 270;  // 2.7 s at 10 ms per block
    void start();
    bool active() const { return remaining > 0; }
    // Fade out over the next block so a touch never cuts a note in half.
    void stop() { stopping = true; }
    void render(Block& out, int level = 3);

private:
    struct Voice {
        float x, y, pitch;
        float level, rise, decay;
        int onset, attack;
    };
    void addSpace();
    Voice voices[38];
    float mono[frames];
    static constexpr int delay = 613;
    int16_t echo[delay];
    int cursor;
    float reflection;
    int remaining = 0;
    bool stopping = false;
    uint32_t noise;
    float air, body, rumble;
};
} // namespace cue
