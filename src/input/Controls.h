#pragma once
#include "../simulation/Conflict.h"
#include "../audio/Radio.h"
#include "../gameplay/Shift.h"
#include "../gameplay/Diversion.h"
#include "../graphics/Labels.h"

namespace atc {
enum class Field { None, Heading, Altitude, Speed };
enum class Action { None, Changed, Choose, Selected, Issued, Cleared, Drill, ShiftOrder };
enum class Drill { Practice, Crossing, Runway, Shift, Diversion, Mayday };
enum class Dispatch { None, HoldShort, Priority, ToBay, HoldBay, Rejoin, Launch };

constexpr int CloseX=426, ValuesX=126, ValueWidth=100;
constexpr int DrillsX=377;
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
    void startDrill(Drill mode);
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
    Action select(int id);
    Action issue();
    Action runway(int x,int y);
    Action shiftPress(int x,int y);
    Action maydayPress(int x);
    Action clearRunway(Clearance request);
    Action adjust(int direction);
};
} // namespace atc
