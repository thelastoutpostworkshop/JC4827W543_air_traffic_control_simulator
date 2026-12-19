#pragma once
#include "Canvas.h"

namespace atc {
struct ShiftReport {
    int score=0,completed=0,delaySeconds=0,conflicts=0;
    const char* headline="";
    const char* advice="";
};

constexpr Box ReplayShift{220,213,246,52}, ExitShift{14,213,196,52};
void drawReport(Canvas& g,const ShiftReport& report);
} // namespace atc
