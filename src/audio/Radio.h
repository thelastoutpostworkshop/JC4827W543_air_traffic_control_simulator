#pragma once
#include "Clips.h"
#include "Cue.h"

namespace radio {
extern Wave waves[ClipCount];
int loadEmbedded();

enum class Alert : uint8_t { None, Traffic, Runway };

enum class Call : uint8_t {
    Inbound, Ready, Hold, Rejoin, Land, Vacated, Wait, Takeoff, Airborne,
    LowFuel, Contact, Heading, Altitude, Speed, Mayday, PriorityLand
};

// Each entry snapshots the callsign and value at command time, never a Flight*.
class Radio {
public:
    int volume=3; // 1..5, mute preserves this setting
    bool muted=false;
    bool suspended=false; // Freeze the current word and pending calls in the pause menu.
    bool lake=false; // Select Lake Haven runway 12 after clear() for a Lake Haven shift.
    uint32_t revision=0;
    void say(const char* callsign,Call kind,int value=0);
    // Set the current hazard each scan. Only a change starts a new warning.
    void alert(Alert type,bool newEncounter=false);
    void replay();
    void clear();
    void render(cue::Block& out);
    bool active() const { return speaking_ && !suspended; }
    const char* callsign() const { return warning_?"TOWER":pilots[int(current_.who)].code; }
    const char* caption() const { return caption_; }
    int pending() const { return pending_; }

private:
    struct Message {
        Clip who;
        Call kind;
        int value;
        Clip word;
        const char* caption;
    };
    static constexpr int Capacity=6;
    Message queue_[Capacity]{},current_{};
    int pending_=0;
    bool speaking_=false,haveLast_=false;
    Alert hazard_=Alert::None;
    bool warning_=false;
    char caption_[24]{};
    Clip words_[6]{};
    int count_=0,index_=0;
    uint32_t position_=0,random_=12345;
    float rumble_=0,band_=0,hiss_=0;
    enum class Part { Open, Word, Gap, Close, Tail };
    Part part_=Part::Open;
    void start(Message m);
    void finish();
    void enqueue(Message m,bool interrupted=false);
    void deferCurrent();
    void remove(int i);
    void append(Clip c) { words_[count_++]=c; }
    int sample();
};
} // namespace radio
