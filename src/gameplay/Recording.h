#pragma once
#include "Shift.h"
#include <algorithm>

namespace atc {
// Only accepted orders are recorded. No frames, audio or radio settings
// need to be copied to reconstruct the shift at a different playback speed.
struct Recording {
    // A re-clearance costs a full 25 s circuit. Allow room for repeated
    // holds, re-clearances and rebookings on all seven flights.
    static constexpr int Capacity=96;
    static_assert(ShiftMs<=(1u<<20) && ShiftCount<=16);
    struct Entry {
        uint32_t ms:20;
        unsigned id:4;
        Order order:4;
    };
    Entry entries[Capacity]{};
    int count=0,played=0;

    void clear() { count=played=0; }

    void record(uint32_t ms,int id,Order order) {
        if (count==Capacity || id<0 || id>=ShiftCount || ms>=ShiftMs ||
            (count && ms<entries[count-1].ms)) return;
        auto& entry=entries[count++];
        entry.ms=ms;
        entry.id=id;
        entry.order=order;
    }

    void start(Shift& s,radio::Radio& com,int scenario,uint32_t seed=0) {
        played=0;
        com.clear();
        radio::Radio silent;
        s.start(silent,scenario,seed);
        playTo(s,silent,0); // A first tap can occur exactly at time zero.
    }

    void advance(Shift& s,radio::Radio& com,uint32_t deltaMs) {
        if (com.active()) com.clear();
        // Only the live receiver is rendered by the speaker driver.
        radio::Radio silent;
        playTo(s,silent,s.ms+std::min(deltaMs,ShiftMs-s.ms));
    }

private:
    void playTo(Shift& s,radio::Radio& silent,uint32_t target) {
        // Split long frames at the original millisecond boundaries. Events
        // run before a tap at the same instant, just as on the touchscreen.
        while (played<count && entries[played].ms<=target) {
            const Entry& e=entries[played++];
            s.advance(e.ms-s.ms,silent);
            if (s.issue(e.id,e.order,silent)) s.focus=e.id;
        }
        s.advance(target-s.ms,silent);
    }
};
} // namespace atc
