#pragma once
#include "../input/Controls.h"
#include "Weather.h"
#include "Benchmarks.h"

namespace atc {
// Reference a map and a composited screen owned by the host or ESP32.
struct Screen {
    Color* frame;
    Color* map;
    Damage previous{}, changed{};
    bool invalid=true;
    bool reportVisible=false;
    Page visible=Page::Radar;
    int shownChoice=-1,mapScenario=-1;
    uint32_t shownSkyMs=0;
    uint32_t radioRevision=0;
    Weather weather{};
    // All four optimized paths share the ESP32-S3 target guard.
    Benchmarks bench{Weather::hasAssembly()};
    void begin();
    void paint(Controls& ui, bool header=true, bool controls=true, bool hintOnly=false);
    void testPattern(int target, uint32_t heap, uint32_t psram, bool closePair=false);
    void benchmarkPanel();
};
constexpr Point Targets[]={{24,24},{455,24},{455,247},{24,247},{240,136}};
constexpr Box BenchButton{278,2,144,40}, TouchButton{10,224,164,42}, ResumeButton{286,224,184,42};
constexpr Box benchChoice(int row,bool fast) {
    return {fast?310:146,37+row*46,160,42};
}
constexpr Box WxCppButton{50,104,156,54}, WxAsmButton{274,104,156,54};
constexpr Box SpeakerButton{55,222,124,44}, PairButton{185,222,110,44}, BackButton{301,222,124,44};
} // namespace atc
