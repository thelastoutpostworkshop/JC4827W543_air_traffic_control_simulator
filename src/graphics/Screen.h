#pragma once
#include "../BuildConfig.h"
#include "../input/Controls.h"
#include "Weather.h"
#include "TileHistory.h"
#if ATC_DEVELOPER_MODE
#include "Benchmarks.h"
#endif

namespace atc {
struct RenderModes {
    CanvasModes canvas;
    WxRenderer weather;
    bool packed,combined;
    TileMode tiles;
};

// Reference a map and a composited screen owned by the host or ESP32.
struct Screen {
    Color* frame;
    Color* map;
    Damage previous{}, changed{};
    bool invalid=true;
    bool reportVisible=false;
    Page visible=Page::Radar;
    int shownChoice=-1,mapScenario=-1,shownLesson=0;
    uint32_t shownSkyMs=0;
    uint32_t radioRevision=0;
    Weather weather{};
#if ATC_DEVELOPER_MODE
    Benchmarks bench{Weather::hasAssembly()};
    void benchmarkPanel(bool updates=false);
#endif
    RenderModes renderModes() const;
    void begin();
    void paint(Controls& ui, bool header=true, bool controls=true, bool hintOnly=false);
    void testPattern(int target, uint32_t heap, uint32_t psram, bool closePair=false, bool inShift=false);
};
constexpr Point Targets[]={{24,24},{455,24},{455,247},{24,247},{240,136}};
#if ATC_DEVELOPER_MODE
constexpr Box BenchButton{278,2,144,40}, TouchButton{10,224,142,42},
              BenchPageButton{158,224,164,42}, ResumeButton{328,224,142,42};
constexpr Box tileChoice(int column) { return {10+column*155,64,150,58}; }
constexpr Box restoreChoice(bool fused) { return {fused?243:10,162,227,52}; }
constexpr Box benchChoice(int row,bool fast) {
    return {fast?310:146,37+row*46,160,42};
}
constexpr Box SpeakerButton{55,222,124,44}, PairButton{185,222,110,44}, BackButton{301,222,124,44};
#else
constexpr Box SpeakerButton{60,222,174,44}, BackButton{246,222,174,44};
#endif
} // namespace atc
