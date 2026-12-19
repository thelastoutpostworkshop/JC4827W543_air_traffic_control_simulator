#pragma once
#include "Separation.h"

namespace atc {
enum class Risk { Clear, Traffic, Departure, Spacing };

struct Conflict {
    Risk kind=Risk::Clear;
    int first=-1,second=-1;
    uint32_t etaMs=0,gapMs=0;
    Point point{};

    bool active() const { return kind!=Risk::Clear; }
    bool urgent() const { return active() && (kind==Risk::Spacing || etaMs<=10000); }
    int seconds() const { return (etaMs+999)/1000; }
    bool involves(int id) const { return first==id || second==id; }
};

// Combine the last flight projection with the current runway schedule.
Conflict predictConflict(const Traffic& traffic,const Encounter& air,bool proposeDeparture);
} // namespace atc
