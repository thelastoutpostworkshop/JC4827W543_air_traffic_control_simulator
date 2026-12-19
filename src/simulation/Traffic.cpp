#include "Traffic.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
constexpr float DegreesToRadians=0.01745329252f;
constexpr float PixelsPerKnotSecond=0.021f;
constexpr int CircleQ=360*4;
constexpr int TurnQ=3, ReturnTurnQ=4; // 30 and 40 degrees per second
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
    const auto duration=stage==Stage::Waiting ? WaitMs : path_.durationMs;
    return 1.f-float(remainingMs)/duration;
}

void Traffic::spawn(int id,bool closePair) {
    Flight& f=flights[id];
    f=Flight{};
    if (id==Overflight) {
        f.stage=Stage::Overflight;
        f.callsign="AFR831";
        f.pos=closePair?Point{225,107}:Point{320,83};
        f.targetHeading=closePair?90:105;
        f.altitudeFt=8500;
        f.speedKt=closePair?160:260;
    } else {
        f.callsign=requests[id][head_[id]];
        if (id==Arrival) {
            arrivalSpawnMs_=ms;
            f.stage=Stage::Approach;
            f.pos=closePair?Point{225,87}:Point{68,174};
            f.targetHeading=closePair?90:70;
            f.altitudeFt=2000;
            f.speedKt=160;
        } else {
            f.stage=Stage::Ready;
            f.pos={201,155};
            f.targetHeading=305;
        }
    }
    f.steer(f.targetHeading*4);
    f.targetAltitude=f.altitudeFt;
    f.targetSpeed=f.speedKt;
    f.speedQ_=f.speedKt*4;
}

void Traffic::reset(bool closePair) {
    ms=remainderMs_=0;
    head_[Arrival]=head_[Departure]=0;
    for (int i=0;i<FlightCount;++i) spawn(i,closePair);
}

const char* Traffic::nextCallsign(int id) const {
    if (id!=Arrival && id!=Departure) return nullptr;
    return requests[id][(head_[id]+1)%QueueSize];
}

int Traffic::occupant() const {
    if (flights[Arrival].stage==Stage::Landing) return Arrival;
    if (flights[Departure].stage==Stage::Takeoff) return Departure;
    return -1;
}

const char* Traffic::blocked(int id,Clearance c) const {
    if (id<0 || id>=FlightCount) return "No flight";
    const Stage stage=flights[id].stage;
    switch (c) {
        case Clearance::Hold:
        case Clearance::Land:
            if (stage!=Stage::Approach) return "Not on approach";
            if (c==Clearance::Hold && flights[id].lowFuel) return "Low fuel";
            if (c==Clearance::Land && occupant()>=0) return "Runway busy";
            return nullptr;
        case Clearance::Wait:
        case Clearance::Takeoff: {
            if (stage==Stage::Waiting) return "Wait active";
            if (stage!=Stage::Ready) return "Not ready";
            if (c==Clearance::Wait) return nullptr;
            if (occupant()>=0) return "Runway busy";
            const Flight& inbound=flights[Arrival];
            if (inbound.stage==Stage::Final && inbound.remainingMs<RunwayMs)
                return "Short final";
            return nullptr;
        }
        case Clearance::Next:
            if (stage!=Stage::Landed && stage!=Stage::Departed) return "In progress";
            return nullptr;
    }
    return "Unavailable";
}

void Flight::follow(Stage s) {
    stage=s;
    returning=false;
    remainingMs=stage==Stage::Waiting?WaitMs:path_.durationMs;
}

bool Traffic::clear(int id,Clearance c) {
    if (blocked(id,c)) return false;
    Flight& f=flights[id];
    switch (c) {
        case Clearance::Hold:
            f.path_.hold(f.pos,f.angle,f.altitudeFt,f.speedKt);
            f.follow(Stage::Holding);
            break;
        case Clearance::Land:
            f.path_.approach(f.pos,f.angle,f.altitudeFt,f.speedKt);
            f.follow(Stage::Final);
            break;
        case Clearance::Wait:
            f.follow(Stage::Waiting);
            break;
        case Clearance::Takeoff:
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
        if (stage!=Stage::Waiting) {
            const Pose p=path_.sample(path_.durationMs-remainingMs);
            pos=p.pos;
            angle=p.angle;
            const int course=int(roundf(angle*4.f/DegreesToRadians))+90*4;
            courseQ_=(course%CircleQ+CircleQ)%CircleQ;
            altitudeFt=p.altitudeFt;
            speedKt=p.speedKt;
            speedQ_=speedKt*4;
        }
        if (remainingMs) return;
        switch (stage) {
            case Stage::Waiting:
                stage=Stage::Ready;
                break;
            case Stage::Holding:
                steer(courseQ_);
                stage=Stage::Approach;
                break;
            case Stage::Final:
                lowFuel=false;
                path_.landing();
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
        const int turn=returning?ReturnTurnQ:TurnQ;
        steer((courseQ_+std::clamp(delta,-turn,turn)+CircleQ)%CircleQ);
    }
    altitudeFt=approach(altitudeFt,targetAltitude,5); // 200 ft/s
    speedQ_=approach(speedQ_,targetSpeed*4,1);        // 10 kt/s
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
        Flight& a=flights[Arrival];
        const uint32_t age=ms-remainderMs_-arrivalSpawnMs_;
        if ((a.stage==Stage::Approach || a.stage==Stage::Holding) && age>=LowFuelMs)
            a.lowFuel=true;
    }
}

void Traffic::project(const Flight& f,int heading,Point* output,int count) {
    Flight forecast=f;
    if (!forecast.returning) forecast.targetHeading=normalize(heading);
    for (int i=0;i<count;++i) {
        forecast.move(500);
        output[i]=forecast.pos;
    }
}
} // namespace atc
