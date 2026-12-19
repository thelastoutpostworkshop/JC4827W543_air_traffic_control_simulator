#include "Controls.h"
#include "../graphics/Labels.h"
#include <algorithm>
#include <cmath>

namespace atc {
using radio::Call;
Controls::Controls() {
    layout();
}

void Controls::reset(bool closePair) {
    cancel();
    selected=-1;
    drill=Drill::Practice;
    com.clear();
    traffic.reset(closePair);
    scan(true);
    runwayChanged=true;
    layout();
}

void Controls::startDrill(Drill mode) {
    reset();
    drill=mode;
    if (mode==Drill::Crossing) traffic.startCrossing();
    if (mode==Drill::Runway) {
        traffic.startRush();
        selected=Departure;
    }
    scan(true);
    layout();
}

void Controls::scan(bool force) {
    // Reuse the projection between scans, but keep the countdown live.
    uint32_t age=traffic.ms-projectedAt;
    if (force || age>=250 || (encounter.etaMs && age>=encounter.etaMs)) {
        encounter=predictSeparation(traffic);
        projectedAt=traffic.ms;
        age=0;
    }
    Encounter air=encounter;
    if (air.etaMs) air.etaMs-=age;
    const Conflict next=predictConflict(traffic,air,traffic.rush || selected==Departure);
    const bool changed=next.kind!=conflict.kind || next.first!=conflict.first ||
                       next.second!=conflict.second;
    if (changed || next.seconds()!=conflict.seconds()) runwayChanged=true;
    conflict=next;
    com.alert(!next.urgent()?radio::Alert::None:
              next.kind==Risk::Traffic?radio::Alert::Traffic:radio::Alert::Runway,changed);
}

void Controls::layout() {
    // Retain the actual boxes on screen for the next touch event.
    const bool showPath=selected>=0 && (traffic.flights[selected].airborne() ||
        traffic.flights[selected].stage==Stage::Takeoff || traffic.flights[selected].stage==Stage::Landing);
    if (showPath) Traffic::project(traffic.flights[selected],routeHeading(),path,PathSize);
    placeLabels(traffic.flights,labels,path,showPath?PathSize:0,
                conflict.active()?&conflict.point:nullptr);
}

void Controls::cancel() {
    edit=Field::None;
    count=repeat=0;
    held=canDrag=dragging=vectors=false;
    radioPanel=speakerTap=drillPanel=drillsTap=false;
}

bool Controls::advance(uint32_t deltaMs) {
    const Flight* f=selected>=0 ? &traffic.flights[selected] : nullptr;
    const int oldHeading=f ? f->heading() : 0;
    const bool returning=f && f->returning;
    const auto& a=traffic.flights[Arrival];
    const auto& d=traffic.flights[Departure];
    const auto& other=traffic.flights[Overflight];
    const Stage beforeOther=other.stage;
    const bool otherFuel=other.lowFuel, spacing=traffic.needsSpacing();
    const int otherSec=other.secondsLeft();
    const Stage beforeA=a.stage, beforeD=d.stage;
    const bool fuel=a.lowFuel;
    const uint32_t before=traffic.ms;
    const int aSec=a.secondsLeft(), dSec=d.secondsLeft();
    const bool slot=a.stage==Stage::Final && a.remainingMs>=RunwayMs;
    traffic.advance(deltaMs);
    // Space out first contacts. Don't play stale requests after a long skip.
    auto crossed=[&](uint32_t at) {
        return before<at && traffic.ms>=at && traffic.ms-at<1000;
    };
    if (crossed(700) && a.stage==Stage::Approach) com.say(a.callsign,Call::Inbound);
    if (crossed(7300) && d.stage==Stage::Ready) com.say(d.callsign,Call::Ready);
    if (!traffic.rush && crossed(15500)) com.say(other.callsign,Call::Contact);
    if (!otherFuel && other.lowFuel) com.say(other.callsign,Call::LowFuel);
    if (beforeOther!=other.stage && other.stage==Stage::Landed) com.say(other.callsign,Call::Vacated);
    if (!fuel && a.lowFuel) com.say(a.callsign,Call::LowFuel);
    if (beforeA==Stage::Holding && a.stage==Stage::Approach && !a.lowFuel)
        com.say(a.callsign,Call::Rejoin);
    if (beforeA!=a.stage && a.stage==Stage::Landed) com.say(a.callsign,Call::Vacated);
    if (beforeD==Stage::Waiting && d.stage==Stage::Ready) com.say(d.callsign,Call::Ready);
    if (beforeD==Stage::Takeoff && d.stage==Stage::Departed) com.say(d.callsign,Call::Airborne);
    runwayChanged=beforeOther!=other.stage || otherSec!=other.secondsLeft() ||
        spacing!=traffic.needsSpacing() || otherFuel!=other.lowFuel ||
        beforeA!=a.stage || beforeD!=d.stage || fuel!=a.lowFuel || aSec!=a.secondsLeft() ||
        dSec!=d.secondsLeft() || slot!=(a.stage==Stage::Final && a.remainingMs>=RunwayMs);
    scan(spacing!=traffic.needsSpacing());
    if (!f) return runwayChanged;
    if (f->returning && !returning) {
        canDrag=dragging=false;
        if (edit==Field::Heading) {
            edit=Field::None;
            repeat=0;
        }
    }
    return runwayChanged || returning!=f->returning ||
        ((vectors || selected==Overflight) && edit==Field::None && !dragging &&
         !returning && oldHeading!=f->heading());
}

Box Controls::choiceBox(int index) const {
    int w=(CloseX-86)/count;
    return {86+index*w,MapBottom,w,Height-MapBottom};
}

int Controls::routeHeading() const {
    return dragging || edit==Field::Heading ? draft : traffic.flights[selected].targetHeading;
}

Action Controls::select(int id) {
    selected=id;
    vectors=false;
    count=0;
    edit=Field::None;
    scan();
    return id<0 ? Action::Changed : Action::Selected;
}

Action Controls::issue() {
    const auto& f=traffic.flights[selected];
    const bool accepted=traffic.command(selected,routeHeading(),
        edit==Field::Altitude ? draft : f.targetAltitude,
        edit==Field::Speed ? draft : f.targetSpeed);
    if (accepted) {
        scan(true);
        if (edit==Field::Altitude) com.say(f.callsign,Call::Altitude,f.targetAltitude);
        else if (edit==Field::Speed) com.say(f.callsign,Call::Speed,f.targetSpeed);
        else com.say(f.callsign,Call::Heading,f.targetHeading);
    }
    dragging=false;
    edit=Field::None;
    return accepted ? Action::Issued : Action::Changed;
}

Action Controls::runway(int x,int y) {
    const Stage stage=traffic.flights[selected].stage;
    if ((stage==Stage::Approach || stage==Stage::Departed) && VectorsButton.contains(x,y)) {
        vectors=true;
        return Action::Changed;
    }
    Clearance request;
    if (traffic.needsSpacing() && selected==Arrival && SpaceButton.contains(x,y)) request=Clearance::Hold;
    else if (stage==Stage::Approach && HoldButton.contains(x,y)) request=Clearance::Hold;
    else if (stage==Stage::Approach && LandButton.contains(x,y)) request=Clearance::Land;
    else if (stage==Stage::Ready && WaitButton.contains(x,y)) request=Clearance::Wait;
    else if (stage==Stage::Ready && TakeoffButton.contains(x,y)) request=Clearance::Takeoff;
    else if ((stage==Stage::Landed || stage==Stage::Departed) && NextButton.contains(x,y))
        request=Clearance::Next;
    else return Action::None;
    if (!traffic.clear(selected,request)) return Action::None;
    scan(true);
    const char* code=traffic.flights[selected].callsign;
    switch (request) {
        case Clearance::Hold:    com.say(code,Call::Hold); break;
        case Clearance::Land:    com.say(code,Call::Land); break;
        case Clearance::Wait:    com.say(code,Call::Wait); break;
        case Clearance::Takeoff: com.say(code,Call::Takeoff); break;
        case Clearance::Next:    com.say(code,selected==Arrival?Call::Inbound:Call::Ready); break;
    }
    lastClearance=request;
    runwayChanged=true;
    return Action::Cleared;
}

Action Controls::adjust(int direction) {
    int before=draft;
    if (edit==Field::Heading) draft=(draft+direction*5+360)%360;
    if (edit==Field::Altitude) draft=std::clamp(draft+direction*500,MinAltitude,MaxAltitude);
    if (edit==Field::Speed) draft=std::clamp(draft+direction*10,MinSpeed,MaxSpeed);
    return before==draft ? Action::None : Action::Changed;
}

Action Controls::press(int x,int y,uint32_t now) {
    if (x<0 || x>=Width || y<0 || y>=Height) return Action::None;
    if (y<MapTop) {
        speakerTap=x<135;
        drillsTap=x>=DrillsX;
        return Action::None;
    }
    if (drillPanel) {
        drillPanel=false;
        if (CrossingButton.contains(x,y)) startDrill(Drill::Crossing);
        else if (RunwayButton.contains(x,y)) startDrill(Drill::Runway);
        else if (PracticeButton.contains(x,y)) startDrill(Drill::Practice);
        else return Action::Changed;
        held=true;
        return Action::Drill;
    }
    if (radioPanel) {
        if (Quieter.contains(x,y)) com.volume=std::max(1,com.volume-1);
        else if (Louder.contains(x,y)) com.volume=std::min(5,com.volume+1);
        else if (Mute.contains(x,y)) com.muted=!com.muted;
        else if (Replay.contains(x,y)) com.replay();
        else if (x>=CloseX || y<MapBottom) radioPanel=false;
        ++com.revision;
        return Action::Changed;
    }
    if (count) {
        for (int i=0;i<count;++i)
            if (choiceBox(i).contains(x,y)) return select(options[i]);
        return select(-1);
    }
    if (edit!=Field::None) {
        if (Apply.contains(x,y)) return issue();
        if (Less.contains(x,y) || More.contains(x,y)) {
            repeat=Less.contains(x,y) ? -1 : 1;
            repeatAt=now+420;
            return adjust(repeat);
        }
        if (x>=CloseX || y<MapBottom) {
            edit=Field::None;
            return Action::Changed;
        }
        return Action::None;
    }
    if (y>=MapBottom) {
        if (showSpacing()) {
            if (SpaceButton.contains(x,y)) {
                select(Arrival);
                return runway(x,y);
            }
            return Action::None;
        }
        if (selected<0) return select(x/(Width/FlightCount));
        if (x>=CloseX && vectors) {
            vectors=false;
            return Action::Changed;
        }
        if (x>=CloseX) return select(-1);
        if (!vectors && (selected!=Overflight || traffic.rush)) return runway(x,y);
        const auto& f=traffic.flights[selected];
        if (!f.canVector() || x<ValuesX) return Action::None;
        switch ((x-ValuesX)/ValueWidth) {
            case 0:
                if (f.returning) return Action::None;
                edit=Field::Heading;
                draft=f.targetHeading;
                break;
            case 1: edit=Field::Altitude; draft=f.targetAltitude; break;
            case 2: edit=Field::Speed; draft=f.targetSpeed; break;
        }
        return Action::Changed;
    }

    // Only an unambiguous contact can start a drag. Explicitly named strips
    // and labels remain usable even when aircraft fly side by side.
    for (int i=0;i<FlightCount;++i) {
        const Point p=traffic.flights[i].pos;
        float dx=x-p.x,dy=y-p.y;
        if (dx*dx+dy*dy<=21*21) options[count++]=i;
    }
    if (count>1) {
        selected=-1;
        scan();
        return Action::Choose;
    }
    int id=count ? options[0] : -1;
    if (id<0) {
        for (int i=0;i<FlightCount;++i)
            if (labels[i].contains(x,y)) {id=i;break;}
    }
    if (id>=0) {
        const Flight& f=traffic.flights[id];
        canDrag=f.canVector() && !f.returning;
        originX=x;
        originY=y;
    }
    return select(id);
}

Action Controls::sample(bool down,int x,int y,uint32_t now) {
    if (!down) {
        held=canDrag=false;
        repeat=0;
        if (speakerTap) {
            speakerTap=false;
            drillPanel=false;
            radioPanel=!radioPanel;
            return Action::Changed;
        }
        if (drillsTap) {
            drillsTap=false;
            radioPanel=false;
            drillPanel=!drillPanel;
            return Action::Changed;
        }
        return dragging ? issue() : Action::None;
    }
    if (!held) {
        held=true;
        return press(x,y,now);
    }
    if (x>=135 || y>=MapTop) speakerTap=false;
    if (x<DrillsX || y>=MapTop) drillsTap=false;
    if (repeat) {
        if (!(repeat<0 ? Less : More).contains(x,y)) repeat=0;
        else if (int32_t(now-repeatAt)>=0) {
            repeatAt=now+130;
            return adjust(repeat);
        }
    }
    if (!canDrag) return Action::None;
    const int dx=x-originX,dy=y-originY;
    if (dx*dx+dy*dy<15*15) {
        if (!dragging) return Action::None;
        dragging=false; // Return to the contact point to cancel the turn.
        return Action::Changed;
    }
    const int heading=(int(roundf(atan2f(float(dx),float(-dy))*11.459156f))*5+360)%360;
    if (dragging && draft==heading) return Action::None;
    dragging=true;
    draft=heading;
    return Action::Changed;
}
} // namespace atc
