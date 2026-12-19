#pragma once
#include "Clips.h"
#include "Cue.h"

namespace radio {
extern Wave waves[ClipCount];
int loadEmbedded();

enum class Call : uint8_t {
    Inbound, Ready, Hold, Rejoin, Land, Vacated, Wait, Takeoff, Airborne,
    LowFuel, Contact, Heading, Altitude, Speed
};

// Each entry snapshots the callsign and value at command time, never a Flight*.
class Radio {
public:
    int volume=3; // 1..5, mute preserves this setting
    bool muted=false;
    uint32_t revision=0;
    void say(const char* callsign,Call kind,int value=0);
    void replay();
    void clear();
    void render(cue::Block& out);
    bool active() const { return speaking_; }
    const char* callsign() const { return assets[int(current_.who)].name; }
    const char* caption() const { return caption_; }
    int pending() const { return pending_; }

private:
    struct Message { Clip who; Call kind; int value; };
    static constexpr int Capacity=6;
    Message queue_[Capacity]{},current_{};
    int pending_=0;
    bool speaking_=false,haveLast_=false;
    char caption_[24]{};
    Clip words_[6]{};
    int count_=0,index_=0;
    uint32_t position_=0,random_=12345;
    enum class Part { Open, Word, Gap, Close, Tail };
    Part part_=Part::Open;
    void start(Message m);
    void remove(int i);
    void append(Clip c) { words_[count_++]=c; }
    int sample();
};
} // namespace radio
