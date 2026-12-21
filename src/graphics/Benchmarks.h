#pragma once
#include "Canvas.h"

namespace atc {
// Each row owns its result and selection. Diagnostics always draws itself
// with the original renderer, even if a test fails.
struct Benchmarks {
    enum Test { WeatherScan, Graphics, Text, Display, Count };
    enum class Status { Idle, Matched, Mismatch, NoMemory };
    struct Result {
        bool fast=false;
        Status status=Status::Idle;
        uint32_t baseUs=0,fastUs=0;
    };
    Result rows[Count]{};
    static constexpr int Runs=6;
    using Clock=uint32_t (*)();
    using Check=bool (*)(const Color*,int,int,int,int);
    using Send=void (*)(const Color*,int,int,int,int,bool);

    explicit Benchmarks(bool optimized=false) {
        for (auto& row:rows) row.fast=optimized;
    }

    CanvasModes modes() const { return {rows[Graphics].fast,rows[Text].fast}; }
    // Only while paused. Both destination frames are separate from the map.
    void compare(Test test,bool fast,const Color* map,Color* frame,Color* scratch,Clock now);
    // Send the same visible pixels each time. Verify wire bytes before timing.
    void compareDisplay(bool fast,const Color* frame,Clock now,Check check,Send send);
};
} // namespace atc
