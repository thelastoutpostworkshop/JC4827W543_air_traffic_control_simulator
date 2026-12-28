#include "Controls.h"
#include "../graphics/Labels.h"
#include "../graphics/DiversionMap.h"
#include "../graphics/ShiftLabels.h"
#include "../graphics/ShiftReport.h"
#include <algorithm>
#include <cmath>

namespace atc {
using radio::Call;
static_assert(TimetableCount==ShiftChoices);
Controls::Controls() {
    layout();
}

void Controls::reset(bool closePair) {
    cancel();
    page=Page::Radar;
    watching=paused=false;
    result={};
    lesson=0;
    selected=-1;
    drill=Drill::Practice;
    diversion={};
    bayAssigned=false;
    com.clear();
    for (auto& t:tracks) t={};
    traffic.reset(closePair);
    scan(true);
    runwayChanged=true;
    layout();
}

void Controls::startDrill(Drill mode,uint32_t seed,bool guided) {
    reset();
    drill=mode;
    for (auto& t:tracks) t={};
    if (mode==Drill::Shift) {
        recording.clear();
        personalBest=false;
        lesson=guided?1:0;
        shift.start(com,guided?0:choice,seed);
        layout();
        return;
    }
    if (mode==Drill::Crossing) traffic.startCrossing();
    if (mode==Drill::Diversion) {
        traffic.startDiversion();
        selected=Arrival;
    }
    if (mode==Drill::Mayday) {
        traffic.startMayday();
        selected=Overflight;
        com.say(traffic.flights[Overflight].callsign,Call::Mayday);
    }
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
        if (diverting() && !diversion.finished()) {
            const auto previous=diversion.risk;
            const auto reason=diversion.blocked;
            const bool hold=diversion.holdSafe;
            diversion.scan(traffic);
            if (previous.kind!=diversion.risk.kind || previous.id!=diversion.risk.id ||
                previous.seconds!=diversion.risk.seconds || reason!=diversion.blocked ||
                hold!=diversion.holdSafe)
                runwayChanged=true;
        }
        encounter=predictSeparation(traffic);
        projectedAt=traffic.ms;
        age=0;
    }
    Encounter air=encounter;
    if (air.etaMs) air.etaMs-=age;
    const bool propose=traffic.rush || (selected==Departure && (!mayday() || traffic.ms>=ReopenMs));
    const Conflict next=predictConflict(traffic,air,propose);
    const bool changed=next.kind!=conflict.kind || next.first!=conflict.first ||
                       next.second!=conflict.second;
    if (changed || next.seconds()!=conflict.seconds()) runwayChanged=true;
    conflict=next;
    com.alert(!next.urgent()?radio::Alert::None:
              next.kind==Risk::Traffic?radio::Alert::Traffic:radio::Alert::Runway,changed);
}

void Controls::layout() {
    if (inShift()) {
        layoutShift(shift,poses,shiftLabels,tracks);
        return;
    }
    // Retain the actual boxes on screen for the next touch event.
    const bool showPath=selected>=0 && (traffic.flights[selected].airborne() ||
        traffic.flights[selected].stage==Stage::Takeoff || traffic.flights[selected].stage==Stage::Landing);
    if (showPath) Traffic::project(traffic.flights[selected],routeHeading(),path,PathSize);
    const bool preview=dragging || edit==Field::Heading;
    if (diverting()) {
        diversion.preview=preview && showPath?
            Diversion::project(traffic.flights[selected],selected,routeHeading(),traffic.ms,mayday()):Threat{};
    }
    const Point* marker=conflict.active()?&conflict.point:nullptr;
    if (!marker && diverting() && !diversion.captured) marker=&Bay;
    placeLabels(traffic.flights,labels,path,showPath && dragging?PathSize:0,marker,tracks,elapsed(),mayday());
}

void Controls::cancel() {
    pending=Leave::None;
    com.suspended=false;
    edit=Field::None;
    count=repeat=0;
    held=canDrag=dragging=vectors=false;
    radioPanel=speakerTap=drillPanel=drillsTap=false;
    weatherPanel=weatherTap=weatherAhead=false;
}

bool Controls::advance(uint32_t deltaMs) {
    if (page!=Page::Radar) {
        // Keep the lights cycling without advancing traffic or replaying the intro.
        if (page==Page::Home) {
            const uint32_t untilWrap=IntroMs+SkyPeriodMs-homeMs;
            if (deltaMs<untilWrap) homeMs+=deltaMs;
            else homeMs=IntroMs+(deltaMs-untilWrap)%SkyPeriodMs;
        }
        return false;
    }
    if (result.finished() || lesson || shiftPaused()) return false;
    if (inShift()) {
        if (shift.finished() || (watching && paused)) return false;
        const uint32_t before=shift.revision;
        if (watching) recording.advance(shift,com,std::min(deltaMs,ShiftMs)*speed);
        else shift.advance(deltaMs,com);
        runwayChanged=before!=shift.revision;
        if (shift.finished()) {
            if (!watching) {
                personalBest=shift.seed?career.finishRandom(shift.scenario,shift.score()):
                                        career.finish(shift.scenario,shift.score());
                savePending=storageOK && (!shift.seed || personalBest);
            }
            watching=paused=false;
            speakerTap=drillsTap=radioPanel=drillPanel=false;
            weatherPanel=weatherTap=weatherAhead=false;
        }
        return runwayChanged;
    }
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
    bool captured=false;
    if (diverting()) {
        if (diversion.finished()) {
            runwayChanged=false;
            return false;
        }
        const bool wasCaptured=diversion.captured;
        diversion.advance(traffic,deltaMs);
        captured=!wasCaptured && diversion.captured;
        if (diversion.finished()) {
            const bool contact=held;
            cancel();
            held=contact;
            conflict={};
            diversion.risk={};
            com.alert(radio::Alert::None);
            if (diversion.result==Outcome::Parked) com.say(a.callsign,Call::Vacated);
            runwayChanged=true;
            return true;
        }
    } else if (drill==Drill::Crossing || drill==Drill::Runway) {
        result.advance(traffic,drill==Drill::Crossing,deltaMs);
        if (result.finished()) {
            const bool contact=held;
            cancel();
            held=contact;
            conflict={};
            com.clear();
            runwayChanged=true;
            return true;
        }
    } else traffic.advance(deltaMs);
    // Space out first contacts. Don't play stale requests after a long skip.
    auto crossed=[&](uint32_t at) {
        return before<at && traffic.ms>=at && traffic.ms-at<1000;
    };
    if (!mayday()) {
        if (crossed(700) && a.stage==Stage::Approach) com.say(a.callsign,Call::Inbound);
        if (crossed(7300) && d.stage==Stage::Ready) com.say(d.callsign,Call::Ready);
        if (!traffic.rush && crossed(15500)) com.say(other.callsign,Call::Contact);
    }
    if (!otherFuel && other.lowFuel) com.say(other.callsign,Call::LowFuel);
    if (beforeOther!=other.stage && other.stage==Stage::Landed && !mayday())
        com.say(other.callsign,Call::Vacated);
    if (!fuel && a.lowFuel) com.say(a.callsign,Call::LowFuel);
    if (beforeA==Stage::Holding && a.stage==Stage::Approach && !a.lowFuel)
        com.say(a.callsign,Call::Rejoin);
    if (beforeA!=a.stage && a.stage==Stage::Landed) com.say(a.callsign,Call::Vacated);
    if (beforeD==Stage::Waiting && d.stage==Stage::Ready) com.say(d.callsign,Call::Ready);
    if (beforeD==Stage::Takeoff && d.stage==Stage::Departed) com.say(d.callsign,Call::Airborne);
    runwayChanged=captured || (mayday() && before/1000!=traffic.ms/1000) ||
        beforeOther!=other.stage || otherSec!=other.secondsLeft() ||
        spacing!=traffic.needsSpacing() || otherFuel!=other.lowFuel ||
        beforeA!=a.stage || beforeD!=d.stage || fuel!=a.lowFuel || aSec!=a.secondsLeft() ||
        dSec!=d.secondsLeft() || slot!=(a.stage==Stage::Final && a.remainingMs>=RunwayMs);
    scan(captured || spacing!=traffic.needsSpacing() || (diverting() && runwayChanged));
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
        if (mayday() && selected==Arrival)
            bayAssigned=f.targetHeading==Diversion::bayHeading(f.pos);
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
    if (diverting() && selected==Arrival && stage==Stage::Approach) {
        if (HoldButton.contains(x,y)) {
            const auto& f=traffic.flights[Arrival];
            if (diversion.captured || f.returning) return Action::None;
            edit=Field::Heading;
            draft=Diversion::bayHeading(f.pos);
            return issue();
        }
        if (LandButton.contains(x,y) && diversion.checkFinal(traffic)) return Action::None;
    }
    if (traffic.needsSpacing() && selected==Arrival && SpaceButton.contains(x,y)) request=Clearance::Hold;
    else if (stage==Stage::Approach && HoldButton.contains(x,y)) request=Clearance::Hold;
    else if (stage==Stage::Approach && LandButton.contains(x,y)) request=Clearance::Land;
    else if (stage==Stage::Ready && WaitButton.contains(x,y)) request=Clearance::Wait;
    else if (stage==Stage::Ready && TakeoffButton.contains(x,y)) request=Clearance::Takeoff;
    else if ((stage==Stage::Landed || stage==Stage::Departed) && NextButton.contains(x,y))
        request=Clearance::Next;
    else return Action::None;
    return clearRunway(request);
}

Action Controls::clearRunway(Clearance request) {
    if (!traffic.clear(selected,request)) return Action::None;
    scan(true);
    const char* code=traffic.flights[selected].callsign;
    switch (request) {
        case Clearance::Hold:    com.say(code,Call::Hold); break;
        case Clearance::Land:    com.say(code,mayday() && selected==Overflight?
                                         Call::PriorityLand:Call::Land); break;
        case Clearance::Wait:    com.say(code,Call::Wait); break;
        case Clearance::Takeoff: com.say(code,Call::Takeoff); break;
        case Clearance::Next:    com.say(code,selected==Arrival?Call::Inbound:Call::Ready); break;
    }
    lastClearance=request;
    runwayChanged=true;
    return Action::Cleared;
}

// The emergency strip keeps each flight in the same slot throughout.
// The renderer and touch handler use the same authorization checks.
Dispatch Controls::dispatch(int id) const {
    if (!mayday() || diversion.finished()) return Dispatch::None;
    if (id==Departure) {
        if (!traffic.blocked(id,Clearance::Wait)) return Dispatch::HoldShort;
        if (!traffic.blocked(id,Clearance::Takeoff)) return Dispatch::Launch;
    } else if (id==Overflight) {
        if (!traffic.blocked(id,Clearance::Land)) return Dispatch::Priority;
    } else if (id==Arrival && traffic.flights[id].stage==Stage::Approach) {
        if (!diversion.captured && !bayAssigned && !traffic.flights[id].returning) return Dispatch::ToBay;
        if (diversion.holdSafe) return Dispatch::HoldBay;
        if (!diversion.blocked) return Dispatch::Rejoin;
    }
    return Dispatch::None;
}

Action Controls::maydayPress(int x) {
    const int id=x<160?Departure:x<320?Overflight:Arrival;
    const auto order=dispatch(id);
    if (order==Dispatch::None) return Action::None;
    select(id);
    switch (order) {
        case Dispatch::HoldShort: return clearRunway(Clearance::Wait);
        case Dispatch::Priority: return clearRunway(Clearance::Land);
        case Dispatch::ToBay: return runway(HoldButton.x,MapBottom);
        case Dispatch::HoldBay:
            return diversion.canHold(traffic)?clearRunway(Clearance::Hold):Action::Changed;
        case Dispatch::Rejoin:
            return diversion.checkFinal(traffic)?Action::Changed:clearRunway(Clearance::Land);
        case Dispatch::Launch: return clearRunway(Clearance::Takeoff);
        default: return Action::None;
    }
}

Action Controls::adjust(int direction) {
    int before=draft;
    if (edit==Field::Heading) draft=(draft+direction*5+360)%360;
    if (edit==Field::Altitude) draft=std::clamp(draft+direction*500,MinAltitude,MaxAltitude);
    if (edit==Field::Speed) draft=std::clamp(draft+direction*10,MinSpeed,MaxSpeed);
    return before==draft ? Action::None : Action::Changed;
}

Action Controls::shiftPress(int x,int y) {
    if (y<MapBottom) {
        for (int i=0;i<ShiftCount;++i) {
            if (!shift.flights[i].visible()) continue;
            const Point p=poses[i].pos;
            const float dx=x-p.x,dy=y-p.y;
            if (shiftLabels[i].contains(x,y) || dx*dx+dy*dy<=18*18) {
                shift.focus=i;
                return Action::Changed;
            }
        }
        shift.focus=shift.next(-1);
        return Action::Changed;
    }
    const int id=shift.focus;
    if (id<0) {
        const int flight=shift.strip(x/160);
        if (flight<0 || !shift.flights[flight].visible()) return Action::None;
        shift.focus=flight;
        return Action::Changed;
    }
    if (CycleButton.contains(x,y)) {
        shift.focus=shift.next(id);
        if (shift.focus==id) shift.focus=-1;
        return Action::Changed;
    }
    if (!PlanButton.contains(x,y) && !NowButton.contains(x,y)) return Action::None;
    const bool plan=PlanButton.contains(x,y);
    const Order order=shift.booking(id).departure?(plan?Order::Queue:Order::Takeoff):
                                             (plan?Order::Hold:Order::Land);
    if (!shift.issue(id,order,com)) return Action::None;
    recording.record(shift.ms,id,order);
    ordered=id;
    lastOrder=order;
    runwayChanged=true;
    return Action::ShiftOrder;
}

void Controls::home(bool intro) {
    reset();
    page=Page::Home;
    homeMs=intro?0:IntroMs;
}

Action Controls::menuPress(int x,int y) {
    const bool skip=page==Page::Home && homeMs<IntroMs;
    if (skip) homeMs=IntroMs; // The same touch can still activate any menu button.
    else if (page==Page::Home && HomeJet.contains(x,y)) {
        homeMs=0;
        return Action::Intro;
    }
    if (page==Page::Help) {
        if (!AboutBack.contains(x,y)) return Action::None;
        page=Page::About;
    } else if (page==Page::About) {
        if (AboutHelp.contains(x,y)) page=Page::Help;
        else if (AboutBack.contains(x,y)) page=Page::Home;
        else return Action::None;
    } else if (page==Page::Career) {
        if (!CareerBack.contains(x,y)) return Action::None;
        page=Page::Home;
    } else if (PortTab.contains(x,y)) choice%=2;
    else if (LakeTab.contains(x,y)) choice=2+choice%2;
    else if (DayButton.contains(x,y)) choice-=choice%2;
    else if (NightButton.contains(x,y)) choice+=1-choice%2;
    else if (CareerHome.contains(x,y)) page=Page::Career;
    else if (AboutHome.contains(x,y)) page=Page::About;
    else if (StartHome.contains(x,y) || PracticeHome.contains(x,y) ||
             RandomHome.contains(x,y) || LearnHome.contains(x,y)) {
        uint32_t seed=0;
        if (RandomHome.contains(x,y)) {
            // Boot entropy on the board, reproducible stream on desktop.
            randomState=randomState*1664525u+1013904223u;
            if (!randomState) randomState=1013904223u;
            seed=randomState;
        }
        startDrill(PracticeHome.contains(x,y)?Drill::Practice:Drill::Shift,seed,LearnHome.contains(x,y));
        held=true;
        return Action::Drill;
    } else return skip?Action::Changed:Action::None;
    return Action::Menu;
}

Action Controls::pausePress(int x,int y) {
    if (pending==Leave::None) {
        if (PauseResume.contains(x,y)) {
            drillPanel=false;
            com.suspended=false;
        } else if (PauseHome.contains(x,y)) pending=Leave::Home;
        else if (PauseRestart.contains(x,y)) pending=Leave::Restart;
        else if (PausePractice.contains(x,y)) pending=Leave::Practice;
        else if (PauseCrossing.contains(x,y)) pending=Leave::Crossing;
        else if (PauseRunway.contains(x,y)) pending=Leave::Runway;
        else if (PauseDivert.contains(x,y)) pending=Leave::Divert;
        else if (PauseMayday.contains(x,y)) pending=Leave::Mayday;
        else return Action::None;
        return Action::Changed;
    }
    if (KeepShift.contains(x,y)) {
        pending=Leave::None;
        return Action::Changed;
    }
    if (!DiscardShift.contains(x,y)) return Action::None;
    const Leave destination=pending;
    switch (destination) {
        case Leave::Home: home(); break;
        case Leave::Restart: startDrill(Drill::Shift,shift.seed); break;
        case Leave::Practice: startDrill(Drill::Practice); break;
        case Leave::Crossing: startDrill(Drill::Crossing); break;
        case Leave::Runway: startDrill(Drill::Runway); break;
        case Leave::Divert: startDrill(Drill::Diversion); break;
        case Leave::Mayday: startDrill(Drill::Mayday); break;
        case Leave::None: return Action::None;
    }
    held=true;
    return destination==Leave::Home?Action::Menu:Action::Drill;
}

Action Controls::lessonPress(int x,int y) {
    if ((lesson==5?LessonHome:LessonExit).contains(x,y)) {
        home();
        held=true;
        return Action::Menu;
    }
    if (lesson==5) {
        if (!LessonStart.contains(x,y)) return Action::None;
        choice=0;
        startDrill(Drill::Shift);
        held=true;
        return Action::Drill;
    }
    // Use the real orders on Port Alder day. Only advance between decisions,
    // so a learner can read the prompt and inspect the radar at leisure.
    const bool queue=lesson==4;
    if (!(queue?PlanButton:NowButton).contains(x,y)) return Action::None;
    const Order order=queue?Order::Queue:lesson==1?Order::Takeoff:Order::Land;
    com.clear();
    if (!shift.issue(lesson-1,order,com)) return Action::None;
    ++lesson;
    if (lesson==3 || lesson==4) {
        radio::Radio silent;
        shift.advance(shift.booking(lesson-1).contact-shift.ms,silent);
    }
    if (lesson<=4) shift.focus=lesson-1;
    runwayChanged=true;
    return Action::Menu;
}

Action Controls::playbackPress(int x,int y) {
    if (WatchPause.contains(x,y)) paused=!paused;
    else if (WatchSpeed.contains(x,y)) speed=speed==4?8:speed==8?1:4;
    else if (WatchExit.contains(x,y)) {
        paused=false;
        advance(ShiftMs);
    } else return Action::None;
    return Action::Playback;
}

Action Controls::press(int x,int y,uint32_t now) {
    if (x<0 || x>=Width || y<0 || y>=Height) return Action::None;
    if (page!=Page::Radar) return menuPress(x,y);
    if (lesson) return lessonPress(x,y);
    if (shiftPaused()) return pausePress(x,y);
    if (result.finished()) {
        if (!DrillRetry.contains(x,y) && !DrillPractice.contains(x,y)) return Action::None;
        startDrill(DrillRetry.contains(x,y)?drill:Drill::Practice);
        held=true;
        return Action::Drill;
    }
    if (watching) return playbackPress(x,y);
    if (inShift() && shift.finished()) {
        if (WatchShift.contains(x,y)) {
            watching=true;
            speed=4;
            for (auto& t:tracks) t={};
            recording.start(shift,com,shift.scenario,shift.seed);
            runwayChanged=true;
            return Action::Playback;
        }
        if (ExitShift.contains(x,y)) {
            home();
            held=true;
            return Action::Menu;
        }
        if (RetryShift.contains(x,y)) startDrill(Drill::Shift,shift.seed);
        else return Action::None;
        held=true;
        return Action::Drill;
    }
    if (y<MapTop) {
        speakerTap=x<135;
        drillsTap=x>=DrillsX;
        weatherTap=!speakerTap && !drillsTap;
        return Action::None;
    }
    if (weatherPanel) {
        if (WeatherButton.contains(x,y)) {
            weather=!weather;
            weatherAhead=false;
        } else if (ForecastButton.contains(x,y) && weather) {
            weatherAhead=!weatherAhead;
        } else if (x>=CloseX || y<MapBottom) {
            weatherPanel=weatherAhead=false;
        } else return Action::None;
        runwayChanged=true;
        return Action::Changed;
    }
    if (drillPanel) {
        drillPanel=false;
        if (HomeButton.contains(x,y)) {
            home();
            held=true;
            return Action::Menu;
        }
        if (ShiftButton.contains(x,y)) startDrill(Drill::Shift);
        else if (CrossingButton.contains(x,y)) startDrill(Drill::Crossing);
        else if (RunwayButton.contains(x,y)) startDrill(Drill::Runway);
        else if (PracticeButton.contains(x,y)) startDrill(Drill::Practice);
        else if (DivertButton.contains(x,y)) startDrill(Drill::Diversion);
        else if (MaydayButton.contains(x,y)) startDrill(Drill::Mayday);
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
    if (inShift()) return shiftPress(x,y);
    if (diverting() && diversion.finished()) {
        if (!RetryButton.contains(x,y) && !ExitButton.contains(x,y)) return Action::None;
        startDrill(RetryButton.contains(x,y)?drill:Drill::Practice);
        held=true;
        return Action::Drill;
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
        if (mayday()) return maydayPress(x);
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
        if (weatherTap) {
            weatherTap=radioPanel=drillPanel=weatherAhead=false;
            weatherPanel=!weatherPanel;
            runwayChanged=true;
            return Action::Changed;
        }
        if ((speakerTap || drillsTap) && weatherPanel) {
            weatherPanel=weatherAhead=false;
            runwayChanged=true;
        }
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
            com.suspended=shiftPaused();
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
    if (x<135 || x>=DrillsX || y>=MapTop) weatherTap=false;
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
