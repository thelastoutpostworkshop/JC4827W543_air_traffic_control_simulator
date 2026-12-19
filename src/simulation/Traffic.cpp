#include "Traffic.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
constexpr float DegreesToRadians=0.01745329252f;
constexpr float PixelsPerKnotSecond=0.021f;
constexpr int CircleQ=360*4;
constexpr int ReturnTurnQ=4; // 40 degrees per second for all edge recoveries
static_assert(StepMs==25,"Update the per-tick rates when changing the time step");

int normalize(int heading) {
    return (heading%360+360)%360;
}

int approach(int current,int target,int amount) {
    return current+std::clamp(target-current,-amount,amount);
}
// Three visible tracks keep the map legible. Each practice queue advances
// independently and recycles its completed callsigns in FIFO order.
constexpr const char* requests[][4]={
    {"ACA452","JBU624","UAL385","DAL790"},
    {"WJA217","POE348","AAL785","FFT212"}
};
constexpr int QueueSize=sizeof(requests[0])/sizeof(requests[0][0]);
// Elapsed times in the runway exercise, starting at 0:50 in the first shift.
constexpr uint32_t FirstFinalMs=12000, PriorityFinalMs=48000;
constexpr uint32_t FuelCallMs=25000, ReleaseMs=30000;
} // namespace

const char* commandName(Clearance c) {
    switch (c) {
        case Clearance::Hold:    return "Hold";
        case Clearance::Land:    return "Land";
        case Clearance::Takeoff: return "Take off";
        case Clearance::Wait:    return "Wait";
        case Clearance::Next:    return "Next";
    }
    return "";
}

const char* Flight::phase() const {
    switch (stage) {
        case Stage::Approach:   return "Approach";
        case Stage::Ready:      return "Holding short";
        case Stage::Overflight: return "Overflight";
        case Stage::Holding:    return "Holding";
        case Stage::Final:      return "Final";
        case Stage::Landing:    return "Rollout";
        case Stage::Landed:     return "Landed";
        case Stage::Waiting:    return "Waiting";
        case Stage::Takeoff:    return "Takeoff";
        case Stage::Departed:   return "Departed";
    }
    return "";
}

float Flight::progress() const {
    if (!remainingMs) return 0;
    const auto duration=resumeMs_ && !spacing_ ? 3*HoldMs : path_.durationMs;
    return 1.f-float(remainingMs)/duration;
}

uint32_t Flight::touchdownMs() const {
    if (stage==Stage::Final) return remainingMs;
    return resumeMs_ ? remainingMs+resumeMs_ : 0;
}

void Flight::setVector(Point position,int heading,int altitude,int speed) {
    pos=position;
    targetHeading=heading;
    steer(heading*4);
    targetAltitude=altitudeFt=altitude;
    targetSpeed=speedKt=speed;
    speedQ_=speed*4;
}

void Traffic::spawn(int id,bool closePair) {
    Flight& f=flights[id];
    f=Flight{};
    if (id==Overflight) {
        f.stage=Stage::Overflight;
        f.callsign="AFR831";
        if (closePair) f.setVector({225,107},90,8500,160);
        else f.setVector({320,83},105,8500,260);
    } else {
        f.callsign=requests[id][head_[id]];
        if (id==Arrival) {
            arrivalSpawnMs_=ms;
            f.stage=Stage::Approach;
            if (closePair) f.setVector({225,87},90,2000,160);
            else f.setVector({68,174},70,2000,160);
        } else {
            f.stage=Stage::Ready;
            f.setVector({201,155},305,0,0);
        }
    }
}

void Traffic::reset(bool closePair) {
    rush=diversion=mayday=priorityCleared=false;
    ms=remainderMs_=0;
    head_[Arrival]=head_[Departure]=0;
    for (int i=0;i<FlightCount;++i) spawn(i,closePair);
}

void Traffic::startCrossing() {
    reset();
    flights[Arrival].setVector({110,89},90,3000,200);
    flights[Overflight].setVector({322,89},270,3000,200);
}

void Traffic::startDiversion() {
    reset();
    diversion=true;
    flights[Arrival].setVector({45,109},90,2000,160);
    flights[Arrival].rates_={3,5,2}; // 30 deg/s, 200 ft/s, 20 kt/s
    flights[Overflight].setVector({411,92},270,3500,230);
    flights[Overflight].rates_={2,3,1}; // 20 deg/s, 120 ft/s, 10 kt/s
}

void Traffic::startMayday() {
    startDiversion();
    diversion=false;
    mayday=true;
    Flight& f=flights[Overflight];
    f.setVector({188,145},66,1000,150);
    f.pos.x-=115*f.direction_.x;
    f.pos.y-=115*f.direction_.y;
    f.secondStand_=true;
    f.path_.approach(f.pos,f.angle,f.altitudeFt,f.speedKt);
    f.path_.durationMs=PriorityTouchdownMs;
    f.follow(Stage::Final);
}

void Flight::rushFinal(bool second) {
    secondStand_=second;
    callsign=requests[Arrival][second?2:1];
    targetHeading=second?270:66;
    steer(targetHeading*4);
    pos=second?Point{410,57}:Point{188-84*direction_.x,145-84*direction_.y};
    targetAltitude=second?4000:1200;
    targetSpeed=second?190:150;
    path_.approach(pos,angle,targetAltitude,targetSpeed);
    path_.durationMs=second?PriorityFinalMs:FirstFinalMs;
    follow(Stage::Final);
    if (resumeMs_) {
        remainingMs=resumeMs_;
        resumeMs_=0;
    }
    sample();
}

void Traffic::startRush() {
    reset();
    rush=true;
    flights[Arrival].rushFinal(false);
    flights[Departure].callsign=requests[Departure][1];
    flights[Overflight].rushFinal(true);
}

const char* Traffic::nextCallsign(int id) const {
    if (rush || diversion || mayday || (id!=Arrival && id!=Departure)) return nullptr;
    return requests[id][(head_[id]+1)%QueueSize];
}

int Traffic::occupant() const {
    if (flights[Arrival].stage==Stage::Landing) return Arrival;
    if (flights[Overflight].stage==Stage::Landing) return Overflight;
    if (flights[Departure].stage==Stage::Takeoff) return Departure;
    return -1;
}

const char* Traffic::blocked(int id,Clearance c) const {
    if (id<0 || id>=FlightCount) return "No flight";
    const Stage stage=flights[id].stage;
    if (mayday) {
        if (id==Overflight && c==Clearance::Land) {
            if (priorityCleared) return "Cleared";
            if (ms>=PriorityDeadlineMs) return "Too late";
            return flights[Departure].stage==Stage::Waiting ? nullptr : "Wait first";
        }
        if (ms<ReopenMs && ((id==Arrival && c==Clearance::Land) ||
                            (id==Departure && c==Clearance::Takeoff))) {
            if (inspecting()) return "Inspection";
            return occupant()>=0 ? "Runway busy" : "Mayday";
        }
        if (c==Clearance::Wait && ms>=ReopenMs) return "Reopened";
    }
    switch (c) {
        case Clearance::Hold:
            if (id==Arrival && needsSpacing()) return nullptr;
            if (flights[id].lowFuel) return "Low fuel";
            [[fallthrough]];
        case Clearance::Land:
            if (stage!=Stage::Approach) return "Not on approach";
            if (c==Clearance::Land && occupant()>=0) return "Runway busy";
            return nullptr;
        case Clearance::Wait:
        case Clearance::Takeoff: {
            if (stage==Stage::Waiting) return "Wait active";
            if (stage!=Stage::Ready) return "Not ready";
            if (c==Clearance::Wait) return nullptr;
            if (occupant()>=0) return "Runway busy";
            for (int i : {Arrival,Overflight}) {
                const uint32_t eta=flights[i].touchdownMs();
                // The first exercise decision can force a missed approach.
                if (rush && i==Arrival && ms<FirstFinalMs) continue;
                if (eta && eta<RunwayMs) return "Short final";
            }
            return nullptr;
        }
        case Clearance::Next:
            if (rush || diversion || mayday) return "Exercise";
            if (stage!=Stage::Landed && stage!=Stage::Departed) return "In progress";
            return nullptr;
    }
    return "Unavailable";
}

void Flight::follow(Stage s) {
    stage=s;
    returning=false;
    remainingMs=path_.durationMs;
}

void Flight::extendHold() {
    spacing_=false;
    remainingMs+=2*HoldMs; // One extra lap would still leave only 14 seconds.
}

uint32_t Traffic::waitDurationMs() const {
    const uint32_t tick=ms-remainderMs_;
    if (mayday) return tick<ReopenMs ? ReopenMs-tick : 0;
    return rush && tick<ReleaseMs ? std::max(WaitMs,ReleaseMs-tick) : WaitMs;
}

bool Traffic::clear(int id,Clearance c) {
    if (blocked(id,c)) return false;
    Flight& f=flights[id];
    switch (c) {
        case Clearance::Hold:
            if (needsSpacing()) {
                f.extendHold();
                break;
            }
            f.path_.hold(f.pos,f.angle,f.altitudeFt,f.speedKt);
            f.follow(Stage::Holding);
            break;
        case Clearance::Land:
            // The emergency aircraft is committed. Never restart its final.
            if (mayday && id==Overflight) {
                priorityCleared=true;
                break;
            }
            f.path_.approach(f.pos,f.angle,f.altitudeFt,f.speedKt);
            f.follow(Stage::Final);
            break;
        case Clearance::Wait:
            f.path_.durationMs=waitDurationMs();
            f.follow(Stage::Waiting);
            break;
        case Clearance::Takeoff:
            if (rush && ms<FirstFinalMs) {
                Flight& a=flights[Arrival];
                a.resumeMs_=a.remainingMs;
                a.spacing_=true;
                a.path_.hold(a.pos,a.angle,a.altitudeFt,a.speedKt);
                a.follow(Stage::Holding);
            }
            f.path_.takeoff();
            f.follow(Stage::Takeoff);
            break;
        case Clearance::Next:
            head_[id]=(head_[id]+1)%QueueSize;
            spawn(id);
            break;
    }
    return true;
}

void Flight::sample() {
    const uint32_t elapsed=resumeMs_ ? (HoldMs-remainingMs%HoldMs)%HoldMs
                                     : path_.durationMs-remainingMs;
    const Pose p=path_.sample(elapsed);
    pos=p.pos;
    angle=p.angle;
    const int course=int(roundf(angle*4.f/DegreesToRadians))+90*4;
    courseQ_=(course%CircleQ+CircleQ)%CircleQ;
    altitudeFt=p.altitudeFt;
    if (resumeMs_) {
        // Climb clear of traffic on final, descending on the last circuit.
        const uint32_t age=(spacing_?HoldMs:3*HoldMs)-remainingMs;
        const uint32_t ramp=spacing_?age:std::min(age,remainingMs);
        altitudeFt=std::min(RushHoldFt,altitudeFt+int(ramp/4));
    }
    speedKt=p.speedKt;
    speedQ_=speedKt*4;
}

void Flight::move(uint32_t dt) {
    // The predictor can jump directly along a procedure. Split at each
    // transition so the forecast and 25 ms simulation agree at touchdown.
    while (dt>0) {
        if (canVector()) {
            step();
            dt-=StepMs;
            continue;
        }
        if (!remainingMs) return;
        uint32_t part=std::min(remainingMs,dt);
        remainingMs-=part;
        dt-=part;
        if (stage!=Stage::Waiting) sample();
        if (remainingMs) return;
        switch (stage) {
            case Stage::Waiting:
                stage=Stage::Ready;
                break;
            case Stage::Holding:
                if (spacing_) {
                    extendHold();
                    break;
                }
                if (resumeMs_) {
                    // Rebuild the fixed final instead of storing another path per flight.
                    rushFinal(false);
                    break;
                }
                steer(courseQ_);
                stage=Stage::Approach;
                break;
            case Stage::Final:
                lowFuel=false;
                path_.landing(secondStand_);
                follow(Stage::Landing);
                break;
            case Stage::Landing:
                stage=Stage::Landed;
                trailCount=0;
                break;
            case Stage::Takeoff:
                stage=Stage::Departed;
                steer(courseQ_);
                targetHeading=heading();
                targetAltitude=3000;
                targetSpeed=190;
                break;
            default: break;
        }
    }
}

bool Traffic::command(int id,int heading,int altitudeFt,int speedKt) {
    if (id<0 || id>=FlightCount) return false;
    Flight& f=flights[id];
    heading=normalize(heading);
    if (!f.canVector() || (f.returning && heading!=f.targetHeading)) return false;
    f.targetHeading=heading;
    f.targetAltitude=std::clamp(altitudeFt,MinAltitude,MaxAltitude);
    f.targetSpeed=std::clamp(speedKt,MinSpeed,MaxSpeed);
    return true;
}

void Flight::steer(int courseQ) {
    courseQ_=courseQ;
    angle=(courseQ_*0.25f-90.f)*DegreesToRadians;
    direction_={cosf(angle),sinf(angle)};
}

void Flight::step() {
    int delta=((returning?recovery_:targetHeading)*4-courseQ_+CircleQ)%CircleQ;
    if (delta>CircleQ/2) delta-=CircleQ;
    if (delta) {
        const int turn=returning?ReturnTurnQ:rates_.turnQ;
        steer((courseQ_+std::clamp(delta,-turn,turn)+CircleQ)%CircleQ);
    }
    altitudeFt=approach(altitudeFt,targetAltitude,rates_.verticalFt);
    speedQ_=approach(speedQ_,targetSpeed*4,rates_.speedQ);
    speedKt=(speedQ_+2)/4;

    const float distance=speedQ_*(0.25f*PixelsPerKnotSecond*StepMs/1000.f);
    pos.x+=direction_.x*distance;
    pos.y+=direction_.y*distance;

    // Keep practice traffic in view. Even a full turn diameter at 300 kt
    // (18.1 px) leaves 20 px for the selected symbol and brackets.
    constexpr int margin=39;
    const bool outside=pos.x<margin || pos.x>Width-margin ||
                       pos.y<MapTop+margin || pos.y>MapBottom-margin;
    if (outside && !returning) {
        // First turn away from nearby edges, then toward the airport.
        // A direct return can run nearly parallel to an edge for too long.
        const float north=pos.y-(MapTop+MapBottom)*0.5f;
        const float east=Width*0.5f-pos.x;
        const float inward=atan2f(east,north);
        const bool side=fabsf(east)>Width*0.5f-margin-20;
        const bool end=fabsf(north)>(MapBottom-MapTop)*0.5f-margin-20;
        recovery_=north>=0 ? 0 : 180;
        if (side) recovery_=end ? (north>=0?45:135) : 90;
        if (east<0) recovery_=normalize(-recovery_);
        targetHeading=normalize(int(roundf(inward/(DegreesToRadians*5)))*5);
    }
    returning=outside;
}

void Flight::remember() {
    if (trailCount) {
        const float dx=pos.x-trail[0].x,dy=pos.y-trail[0].y;
        if (dx*dx+dy*dy<6*6) return;
    }
    if (trailCount<5) ++trailCount;
    for (int i=trailCount-1;i>0;--i) trail[i]=trail[i-1];
    trail[0]=pos;
}

void Traffic::advance(uint32_t elapsedDeltaMs) {
    ms+=elapsedDeltaMs;
    remainderMs_+=elapsedDeltaMs;
    while (remainderMs_>=StepMs) {
        remainderMs_-=StepMs;
        for (Flight& f : flights) {
            if (f.canVector() || (f.remainingMs && f.stage!=Stage::Waiting)) f.remember();
            f.move(StepMs);
        }
        // Evaluate at this tick, even when one frame spans several steps.
        if (rush) {
            Flight& priority=flights[Overflight];
            if (priority.stage==Stage::Final && ms-remainderMs_>=FuelCallMs)
                priority.lowFuel=true;
            continue;
        }
        if (diversion || mayday) continue;
        Flight& a=flights[Arrival];
        const uint32_t age=ms-remainderMs_-arrivalSpawnMs_;
        if ((a.stage==Stage::Approach || a.stage==Stage::Holding) && age>=LowFuelMs)
            a.lowFuel=true;
    }
}

void Traffic::project(const Flight& f,int heading,Point* output,int count) {
    Flight future=f;
    if (!future.returning) future.targetHeading=normalize(heading);
    for (int i=0;i<count;++i) {
        future.move(500);
        output[i]=future.pos;
    }
}
} // namespace atc
