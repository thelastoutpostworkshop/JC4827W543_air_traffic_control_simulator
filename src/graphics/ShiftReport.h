#pragma once
#include "Canvas.h"

namespace atc {
struct ShiftReport {
    int score=0,completed=0,delaySeconds=0,conflicts=0;
    const char* headline="";
    const char* advice="";
    int scenario=0,best=0;
    bool personalBest=false,storageOK=true,random=false;
};

constexpr Box ExitShift{14,213,120,52}, WatchShift{142,213,174,52}, RetryShift{324,213,142,52};
void drawReport(Canvas& g,const ShiftReport& report);
} // namespace atc
