#pragma once
#include "../simulation/Conflict.h"
#include "../audio/Radio.h"
#include "../audio/Intro.h"
#include "../gameplay/Shift.h"
#include "../gameplay/Career.h"
#include "../gameplay/Recording.h"
#include "../gameplay/Diversion.h"
#include "../gameplay/DrillResult.h"
#include "../graphics/Labels.h"

namespace atc {
enum class Field { None, Heading, Altitude, Speed };
enum class Action { None, Changed, Choose, Selected, Issued, Cleared, Drill, ShiftOrder, Menu, Playback, Intro };
enum class Page { Radar, Home, Career, About, Help };
enum class Drill { Practice, Crossing, Runway, Shift, Diversion, Mayday };
enum class Leave { None, Home, Restart, Practice, Crossing, Runway, Divert, Mayday };
enum class Dispatch { None, HoldShort, Priority, ToBay, HoldBay, Rejoin, Launch };

constexpr int CloseX=426, ValuesX=126, ValueWidth=100;
constexpr int DrillsX=377;
constexpr Box HomeButton{0,112,Width,54};
constexpr Box HomeJet{313,17,129,68};
constexpr uint32_t IntroMs=cue::Intro::blocks*1000u*cue::frames/cue::sampleRate;
constexpr uint32_t SkyPeriodMs=4800;
constexpr Box PortTab{0,109,240,44}, LakeTab{240,109,240,44};
constexpr Box DayButton{8,155,228,54}, NightButton{244,155,228,54};
constexpr Box CareerHome{10,62,136,43}, AboutHome{152,62,61,43}, AboutBack{379,6,93,42};
constexpr Box AboutHelp{184,222,184,44};
constexpr Box LearnHome{8,216,95,48}, PracticeHome{109,216,104,48},
              RandomHome{219,216,120,48}, StartHome{345,216,127,48};
constexpr Box PauseResume{14,208,452,51}, PauseHome{14,83,142,49}, PauseRestart{168,83,144,49},
              PausePractice{324,83,142,49}, PauseCrossing{14,143,106,52}, PauseRunway{129,143,106,52},
              PauseDivert{244,143,106,52}, PauseMayday{359,143,107,52},
              KeepShift{14,195,220,58}, DiscardShift{246,195,220,58};
constexpr Box LessonExit{383,0,97,44}, LessonStart{205,208,261,51}, LessonHome{14,208,179,51};
constexpr Box CareerBack{12,217,456,47};
constexpr Box WatchPause{202,220,94,52}, WatchSpeed{296,220,76,52}, WatchExit{372,220,108,52};
constexpr Box MaydayButton{0,166,Width,54};
constexpr Box ForecastButton{196,220,112,52}, WeatherButton{308,220,118,52};
constexpr Box ShiftButton{0,220,96,52}, CrossingButton{96,220,88,52},
              RunwayButton{184,220,88,52}, PracticeButton{272,220,86,52},
              DivertButton{358,220,68,52}, RetryButton{240,220,120,52}, ExitButton{360,220,120,52},
              SpaceButton{231,220,249,52};
constexpr Box PlanButton{124,220,116,52}, NowButton{240,220,150,52},
              CycleButton{390,220,90,52};
constexpr Box Quieter{100,220,56,52}, Louder{156,220,56,52},
              Mute{212,220,106,52}, Replay{318,220,108,52};
constexpr Box Less{112,MapBottom,60,52}, More{270,MapBottom,60,52},
              Apply{336,MapBottom,90,52};
constexpr Box HoldButton{116,MapBottom,90,52}, LandButton{206,MapBottom,100,52},
              VectorsButton{306,MapBottom,120,52}, WaitButton{130,MapBottom,130,52},
              TakeoffButton{260,MapBottom,166,52}, NextButton{116,MapBottom,190,52};

// Shared by the touchscreen and desktop preview. Only an explicit Apply or
// the end of a drag changes a clearance. The simulation keeps running.
struct Controls {
    Page page=Page::Radar;
    int choice=0;
    Career career;
    bool savePending=false,storageOK=true,personalBest=false;
    bool soundOK=true;
    uint32_t randomState=1;
    int lesson=0;
    Leave pending=Leave::None;
    DrillResult result{};
    Recording recording;
    bool watching=false,paused=false;
    int speed=4;
    uint32_t homeMs=IntroMs;
    void home(bool intro=false);
    Traffic traffic;
    radio::Radio com;
    bool radioPanel=false, drillPanel=false;
    bool weather=true, weatherPanel=false, weatherAhead=false;
    Drill drill=Drill::Practice;
    Diversion diversion;
    bool bayAssigned=false;
    bool mayday() const { return drill==Drill::Mayday; }
    bool diverting() const { return drill==Drill::Diversion || mayday(); }
    uint32_t weatherTime(uint32_t ahead=0) const {
        return diverting()?stormTime(elapsed()+ahead,mayday()):elapsed()+ahead;
    }
    Dispatch dispatch(int id) const;
    Shift shift;
    Pose poses[ShiftCount]{};
    Box shiftLabels[ShiftCount]{};
    bool inShift() const { return drill==Drill::Shift; }
    uint32_t elapsed() const { return inShift()?shift.ms:traffic.ms; }
    int ordered=-1;
    Order lastOrder=Order::Land;
    Conflict conflict;
    Box labels[FlightCount]{};
    static constexpr int PathSize=32;
    Point path[PathSize]{};
    int selected=-1;
    int options[FlightCount]{}, count=0;
    Field edit=Field::None;
    int draft=0;
    bool dragging=false;
    bool vectors=false, runwayChanged=false;
    Clearance lastClearance=Clearance::Hold;

    Controls();
    void reset(bool closePair=false);
    void startDrill(Drill mode,uint32_t seed=0,bool guided=false);
    bool shiftPaused() const { return inShift() && drillPanel; }
    bool showSpacing() const {
        return traffic.needsSpacing() && !count && !dragging && edit==Field::None && !vectors;
    }
    void layout();
    bool advance(uint32_t deltaMs); // true if the command bar changed
    Action sample(bool down,int x,int y,uint32_t now);
    void cancel();
    int routeHeading() const;
    Box choiceBox(int index) const;

private:
    LabelTrack tracks[ShiftCount]{};
    bool held=false, canDrag=false, speakerTap=false, drillsTap=false, weatherTap=false;
    Encounter encounter;
    uint32_t projectedAt=0;
    void scan(bool force=false);
    int originX=0,originY=0,repeat=0;
    uint32_t repeatAt=0;

    Action press(int x,int y,uint32_t now);
    Action menuPress(int x,int y);
    Action pausePress(int x,int y);
    Action lessonPress(int x,int y);
    Action playbackPress(int x,int y);
    Action select(int id);
    Action issue();
    Action runway(int x,int y);
    Action shiftPress(int x,int y);
    Action maydayPress(int x);
    Action clearRunway(Clearance request);
    Action adjust(int direction);
};
} // namespace atc
