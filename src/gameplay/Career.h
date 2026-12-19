#pragma once
#include <stdint.h>

namespace atc {
constexpr int ShiftChoices=4;
inline const char* airportName(int id) { return id<2?"Port Alder":"Lake Haven"; }
inline const char* shiftName(int id) { return id%2?"Night":"Day"; }

// The four personal bests determine the rank. Retrying an easier roster
// cannot farm stars. A score of zero still counts as a completed shift.
struct Career {
    int best[ShiftChoices]={-1,-1,-1,-1};
    int last=0;
    uint32_t shifts=0;

    static int stars(int score) { return (score>=200)+(score>=450)+(score>=650); }
    int total() const {
        int n=0;
        for (int points:best) n+=stars(points);
        return n;
    }
    const char* rank() const {
        constexpr const char* names[]={"Trainee","Controller","Senior","Supervisor","Tower chief"};
        return names[total()/3];
    }
    bool finish(int id,int score) {
        if (id<0 || id>=ShiftChoices || score<0 || score>700) return false;
        last=id;
        if (shifts<UINT32_MAX) ++shifts;
        if (score<=best[id]) return false;
        best[id]=score;
        return true;
    }

    // Store one versioned NVS blob. Never persist a raw C++ object or
    // pointers. A missing, truncated or incompatible entry leaves us intact.
    struct Save { uint32_t version,shifts,last,points[ShiftChoices]; };
    Save pack() const {
        Save data{1,shifts,uint32_t(last),{}};
        for (int i=0;i<ShiftChoices;++i) data.points[i]=uint32_t(best[i]+1);
        return data;
    }
    bool restore(const Save& data) {
        if (data.version!=1 || data.last>=ShiftChoices || !data.points[data.last]) return false;
        unsigned played=0;
        for (auto p:data.points) {
            if (p>701) return false;
            if (p) ++played;
        }
        if (data.shifts<played) return false;
        for (int i=0;i<ShiftChoices;++i) best[i]=int(data.points[i])-1;
        shifts=data.shifts;
        last=int(data.last);
        return true;
    }
};
} // namespace atc
