#pragma once
#include "../simulation/Demo.h"

namespace atc {
// Reference a map and a composited screen owned by the host or ESP32.
struct Screen {
    Color* frame;
    Color* map;
    Damage previous{}, changed{};
    bool invalid=true;
    void begin();
    void paint(const Scene& scene, int selected, bool header=true, bool controls=true);
    void testPattern(int target, uint32_t heap, uint32_t psram);
};
constexpr Point Targets[]={{24,24},{455,24},{455,247},{24,247},{240,136}};
constexpr Box SpeakerButton{78,222,150,44}, BackButton{252,222,150,44};
} // namespace atc
