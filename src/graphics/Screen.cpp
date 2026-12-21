#include "Screen.h"
#include "Map.h"
#include "../simulation/Airfield.h"
#include "Menu.h"
#include "ShiftView.h"
#include "ShiftReport.h"
#include "DiversionMap.h"
#include "EmergencyView.h"
#include "DrillResultView.h"
#include "RunwayResponse.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <algorithm>

namespace atc {
namespace {
constexpr Color white=rgb(0xf1f8ff), soft=rgb(0xaec4d7), panel=rgb(0x091b2d);
constexpr Color edge=rgb(0x28465e), cyan=rgb(0x40dcff), green=rgb(0x60e5b1);
constexpr Color amber=rgb(0xffc070), red=rgb(0xff696d);
constexpr Color colors[]={cyan,amber,rgb(0xb8aeff)};
constexpr Color rain[]={rgb(0x37d272),rgb(0xffdb36),rgb(0xff5158)};

void weatherBadge(Canvas& g,const Controls& ui) {
    g.roundRect({141,2,48,25},6,ui.weatherPanel?rgb(0x13536a):rgb(0x12344a));
    if (ui.weatherAhead) g.text(149,15,"+30",Font::Bold,amber);
    else g.text(151,15,"WX",Font::Bold,ui.weather?white:soft);
    for (int i=0;i<3;++i)
        g.roundRect({149+11*i,19,10,3},1,ui.weather?rain[i]:edge);
}

void speaker(Canvas& g,int x,int y,bool muted,Color bg) {
    const Color tint=muted?amber:cyan;
    const Point cone[]={{x-9.f,y-3.f},{x-5.f,y-3.f},{float(x),y-8.f},
                        {float(x),y+8.f},{x-5.f,y+3.f},{x-9.f,y+3.f}};
    g.polygon(cone,6,tint);
    if (muted) {
        g.line(x-9,y-9,x+8,y+8,bg,4);
        g.line(x-9,y-9,x+8,y+8,amber,2);
        return;
    }
    for (int r : {4,8}) {
        g.line(x+r/2+1,y-r+1,x+r+1,y-r/3,tint,1.6f);
        g.line(x+r+1,y-r/3,x+r+1,y+r/3,tint,1.6f);
        g.line(x+r+1,y+r/3,x+r/2+1,y+r-1,tint,1.6f);
    }
}

} // namespace

void warning(Canvas& g,int x,int y,Color tint) {
    const Point triangle[]={{float(x),y-6.f},{x+6.5f,y+5.f},{x-6.5f,y+5.f}};
    g.polygon(triangle,3,tint);
    g.line(x,y-2,x,y+1,panel,1.5f);
    g.dot(x,y+3,0.9f,panel);
}

static void header(Canvas& g,const Controls& ui) {
    const Traffic& scene=ui.traffic;
    g.rect({0,0,Width,MapTop},panel);
    g.rect({0,MapTop-1,Width,1},edge);
    if (ui.watching) {
        g.text(12,20,"Instant replay",Font::Bold,cyan);
    } else speaker(g,16,14,ui.com.muted,panel);
    if (!ui.watching && ui.com.active()) {
        g.text(33,13,ui.com.callsign(),Font::Bold,cyan);
        g.text(33,25,ui.com.caption(),Font::Small,white);
    } else if (!ui.watching) {
        g.text(34,20,airportName(ui.inShift()?ui.shift.scenario:0),Font::Title,white);
    }
    for (int x : {135,DrillsX}) g.rect({x,7,1,16},edge);
    // A conflict takes precedence over the badge. The centre of the
    // header remains a touch target even during a warning.
    if (!(ui.inShift()?ui.shift.warning:ui.conflict).active()) weatherBadge(g,ui);
    if (ui.inShift()) {
        shiftHeader(g,ui.shift);
        if (ui.watching) {
            g.rect({380,15,100,13},panel);
            g.text(386,25,ui.paused?"Paused":"Playing",Font::Small,cyan);
        }
        return;
    }
    const Flight& a=scene.flights[Arrival];
    const Flight& other=scene.flights[Overflight];
    char line[40];
    // Make the practice menu available even with a warning on screen.
    g.text(386,13,"Drills",Font::Bold,cyan);
    g.line(431,7,435,11,cyan,1.8f);
    g.line(435,11,439,7,cyan,1.8f);
    if (ui.diverting()) {
        g.text(386,25,ui.mayday()?"Mayday":"Divert",Font::Small,soft);
        if ((a.stage==Stage::Approach || a.stage==Stage::Holding) && !ui.diversion.finished()) {
            const uint32_t left=(JoinLimit-scene.ms+999)/1000;
            snprintf(line,sizeof(line),"%u:%02u",unsigned(left/60),unsigned(left%60));
            g.text(444,20,line,Font::Small,left<=15?amber:white);
        }
    } else if (scene.rush) {
        const uint32_t sec=50+scene.ms/1000;
        snprintf(line,sizeof(line),"%u:%02u",unsigned(sec/60),unsigned(sec%60));
        g.text(444,20,line,Font::Small,white);
        g.text(386,25,"Runway",Font::Small,soft);
    } else if (ui.drill==Drill::Crossing) {
        snprintf(line,sizeof(line),"Crossing  %lus",(unsigned long)((CrossingLimitMs-scene.ms+999)/1000));
        g.text(386,25,line,Font::Small,soft);
    } else if (a.lowFuel) {
        warning(g,461,15);
        g.text(386,25,"Low fuel",Font::Small,amber);
    } else {
        const uint32_t sec=(14*3600+32*60+scene.ms/1000)%86400;
        snprintf(line,sizeof(line),"%02u:%02u:%02u Z",unsigned(sec/3600),unsigned(sec/60%60),unsigned(sec%60));
        g.text(386,25,line,Font::Small,soft);
    }

    const Conflict& c=ui.conflict;
    if (c.active()) {
        const Color tint=c.urgent()?red:amber;
        g.roundRect({139,1,235,27},5,c.urgent()?rgb(0x541f30):rgb(0x453320));
        warning(g,153,14,tint);
        const char* title=c.kind==Risk::Traffic?"Traffic":
                          c.kind==Risk::Departure?"RWY 07   Wait":"RWY 07   Hold";
        g.text(167,13,title,Font::Bold,tint);
        snprintf(line,sizeof(line),"%s  /  %s",scene.flights[c.first].callsign,scene.flights[c.second].callsign);
        g.text(167,25,line,Font::Small,white);
        if (c.kind==Risk::Spacing) snprintf(line,sizeof(line),"%us gap",unsigned(c.gapMs/1000));
        else if (c.seconds()) snprintf(line,sizeof(line),"%ds",c.seconds());
        else snprintf(line,sizeof(line),"NOW");
        g.text(366-g.measure(line,Font::Title),20,line,Font::Title,tint);
        return;
    }

    if (ui.mayday()) {
        maydayHeader(g,ui);
        return;
    }
    if (ui.diverting()) {
        const auto& d=ui.diversion;
        const Threat& risk=d.risk;
        if (d.finished()) {
            const bool success=d.result==Outcome::Parked;
            g.text(200,20,success?"Runway 07 clear":"Drill stopped",Font::Bold,success?green:red);
        } else if (risk.active()) {
            const Color tint=risk.seconds<=10?red:amber;
            g.roundRect({193,2,180,25},5,risk.seconds<=10?rgb(0x541f30):rgb(0x453320));
            warning(g,205,15,tint);
            g.text(217,13,risk.kind==Outcome::Storm?"Storm ahead":"Terrain ahead",Font::Bold,tint);
            g.text(217,25,scene.flights[risk.id].callsign,Font::Small,white);
            snprintf(line,sizeof(line),"%ds",risk.seconds);
            g.text(367-g.measure(line,Font::Bold),20,line,Font::Bold,tint);
        } else if (a.stage==Stage::Approach) {
            g.text(199,13,d.title(),Font::Bold,green);
            g.text(199,25,d.captured?(d.blocked?d.blocked:"Rejoin runway 07"):"Keep clear of storms",Font::Small,soft);
        } else {
            g.text(199,20,a.stage==Stage::Final?"Final 07":"Rollout 07",Font::Bold,green);
            snprintf(line,sizeof(line),"%ds",a.secondsLeft());
            g.text(367-g.measure(line,Font::Bold),20,line,Font::Bold,white);
        }
        return;
    }
    const int occupant=scene.occupant();
    const bool busy=occupant>=0;
    const Flight& next=other.stage==Stage::Final &&
        (a.stage!=Stage::Final || other.remainingMs<a.remainingMs)?other:a;
    const bool final=next.stage==Stage::Final;
    const Color state=busy?amber:final?cyan:green;
    g.rect({267,7,1,16},edge);
    g.text(197,13,"RWY 07",Font::Bold,white);
    g.dot(202,21,3,state);
    g.text(211,25,busy?"BUSY":final?"FINAL":"OPEN",Font::Small,state);
    if (busy || final || a.stage==Stage::Holding) {
        const auto& f=busy?scene.flights[occupant]:next;
        g.text(274,19,f.callsign,Font::Bold,white);
        if (f.stage==Stage::Final && f.remainingMs<RunwayMs && f.secondsLeft()==16)
            snprintf(line,sizeof(line),"<16s");
        else snprintf(line,sizeof(line),"%ds",f.secondsLeft());
        g.text(370-g.measure(line,Font::Small),19,line,Font::Small,state);
    } else if (scene.rush) {
        g.text(277,19,"Clear",Font::Bold,green);
    } else {
        g.text(274,19,"Next",Font::Small,soft);
        g.text(307,19,a.stage==Stage::Landed?scene.nextCallsign(Arrival):a.callsign,Font::Bold,white);
    }
}

// The same silhouette is used in the flight strip and on the map.
void jet(Canvas& g,Point pos,float angle,float scale,Color color) {
    constexpr Point design[]={{12,0},{10,-1.4f},{4,-1.8f},{-2,-10},{-4,-10},
        {-1.5f,-1.7f},{-7,-1.2f},{-9.5f,-4},{-11,-4},{-10,0},{-11,4},
        {-9.5f,4},{-7,1.2f},{-1.5f,1.7f},{-4,10},{-2,10},{4,1.8f},{10,1.4f}};
    const float c=cosf(angle)*scale,s=sinf(angle)*scale;
    Point pts[18];
    for (int i=0;i<18;++i)
        pts[i]={pos.x+c*design[i].x-s*design[i].y,pos.y+s*design[i].x+c*design[i].y};
    g.polygon(pts,18,color);
    for (int i=0;i<18;++i) {
        auto p=pts[i],q=pts[(i+1)%18];
        g.line(p.x,p.y,q.x,q.y,color,0.9f);
    }
}

namespace {
void stripIcon(Canvas& g, int x, int id) {
    constexpr float angles[]={0.39f,-0.42f,0};
    jet(g,{float(x),244.f},angles[id],0.88f,colors[id]);
    if (id!=2) g.line(x-10,256,x+10,256,colors[id],1.7f);
}

constexpr Color button=rgb(0x15374e), enabled=rgb(0x066885);
void centered(Canvas& g,Box box,int baseline,const char* text,Font font,Color color) {
    g.text(box.x+(box.w-g.measure(text,font))/2,baseline,text,font,color);
}

void closeIcon(Canvas& g) {
    g.rect({CloseX,231,1,31},edge);
    g.line(447,240,460,253,white,2);
    g.line(460,240,447,253,white,2);
}

void weatherBar(Canvas& g,const Controls& ui) {
    g.rect({0,MapBottom,Width,2},ui.weatherAhead?amber:cyan);
    g.text(10,242,ui.weatherAhead?"Forecast   +30s":ui.weather?"Weather radar":"Radar hidden",
           Font::Bold,ui.weatherAhead?amber:white);
    constexpr const char* names[]={"Light","Heavy","Storm"};
    for (int i=0;i<3;++i) {
        const int x=11+60*i;
        g.dot(x+4,256,4,rain[i]);
        g.text(x+12,260,names[i],Font::Small,soft);
    }
    for (Box b:{ForecastButton,WeatherButton})
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,b.x==ForecastButton.x && ui.weather?enabled:button);
    centered(g,ForecastButton,251,ui.weatherAhead?"Live WX":"+30s WX",Font::Bold,ui.weather?white:soft);
    centered(g,WeatherButton,251,ui.weather?"Hide WX":"Show WX",Font::Bold,white);
    closeIcon(g);
}

void radioBar(Canvas& g,const Controls& ui) {
    const Color tint=ui.com.muted?amber:cyan;
    g.rect({0,MapBottom,Width,2},tint);
    g.text(10,243,ui.soundOK?"Radio":"Unsaved",Font::Bold,ui.soundOK?white:amber);
    char volume[16];
    snprintf(volume,sizeof(volume),"%d%%",int(ui.com.volume)*20);
    if (ui.soundOK) g.text(92-g.measure(volume,Font::Small),243,volume,Font::Small,tint);
    for (int i=0;i<5;++i)
        g.roundRect({10+17*i,252,14,6},2,i<ui.com.volume?tint:edge);
    for (Box b : {Quieter,Louder,Mute,Replay})
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,b.x==Replay.x?enabled:button);
    for (Box b : {Quieter,Louder}) {
        const int x=b.x+b.w/2;
        const bool up=b.x==Louder.x;
        Color color=(up?ui.com.volume==5:ui.com.volume==1)?soft:white;
        g.line(x-7,246,x+7,246,color,2);
        if (up) g.line(x,239,x,253,color,2);
    }
    speaker(g,Mute.x+21,246,ui.com.muted,button);
    centered(g,{Mute.x+30,Mute.y,Mute.w-30,Mute.h},251,
             ui.com.muted?"Unmute":"Mute",Font::Bold,white);
    centered(g,Replay,251,"Replay",Font::Bold,white);
    closeIcon(g);
}

void commandBar(Canvas& g,const Controls& ui) {
    const Flight& f=ui.traffic.flights[ui.selected];
    const bool hdg=ui.edit==Field::Heading || ui.dragging;
    const bool altitude=ui.edit==Field::Altitude;
    g.text(12,243,f.callsign,Font::Title,white);
    g.text(12,260,hdg?"Heading":altitude?"Altitude / ft":"Speed / kt",Font::Body,soft);
    char value[12];
    snprintf(value,sizeof(value),hdg?"%03d":"%d",ui.draft);
    if (ui.dragging) {
        const auto& risk=ui.diversion.preview;
        const Color tint=risk.active()?red:green;
        g.roundRect({117,225,76,42},7,risk.active()?rgb(0x541f30):rgb(0x124035));
        centered(g,{117,225,76,42},252,value,Font::Title,tint);
        g.circle(177,240,2,tint,1.3f);
        g.text(213,243,!risk.active()?"Release to turn":
               risk.kind==Outcome::Storm?"Storm on route":"Terrain below 3000 ft",Font::Title,tint);
        g.text(213,260,"Drag back to cancel",Font::Body,soft);
        return;
    }
    for (Box b : {Less,More,Apply})
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,b.x==Apply.x ? enabled : button);
    for (Box b : {Less,More}) {
        const int x=b.x+b.w/2;
        g.line(x-7,246,x+7,246,white,2);
        if (b.x==More.x) g.line(x,239,x,253,white,2);
    }
    const Box middle{172,MapBottom,98,52};
    centered(g,middle,242,"TARGET",Font::Small,soft);
    centered(g,middle,261,value,Font::Title,cyan);
    if (hdg) g.circle(243,250,2,cyan,1.3f);
    centered(g,Apply,251,"Apply",Font::Bold,ui.diversion.preview.active()?red:white);
    closeIcon(g);
}

void runwayBar(Canvas& g,const Controls& ui) {
    const Traffic& traffic=ui.traffic;
    const Flight& f=traffic.flights[ui.selected];
    g.text(10,243,f.callsign,Font::Title,white);
    g.text(10,260,f.phase(),Font::Body,soft);

    auto action=[&](Box b,const char* label,const char* detail,Color fill,bool disabled=false) {
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,disabled?rgb(0x192b38):fill);
        centered(g,b,detail?243:251,label,Font::Bold,disabled?soft:white);
        if (detail) centered(g,b,259,detail,Font::Small,disabled?amber:rgb(0xcbeef5));
    };
    auto clearance=[&](Box b,Clearance c,const char* detail,Color fill) {
        const char* reason=traffic.blocked(ui.selected,c);
        action(b,commandName(c),reason?reason:detail,fill,reason!=nullptr);
    };
    if (f.stage==Stage::Ready) {
        const bool early=traffic.rush && traffic.flights[Arrival].stage==Stage::Final &&
                         traffic.flights[Arrival].remainingMs<RunwayMs;
        clearance(WaitButton,Clearance::Wait,traffic.waitDurationMs()>WaitMs?"Until 1:20":"10 sec",
                  early?enabled:button);
        clearance(TakeoffButton,Clearance::Takeoff,early?"Forces a hold":"RWY 07",
                  early?rgb(0x713d29):enabled);
        return;
    }
    if (f.stage==Stage::Approach) {
        if (ui.diverting()) {
            const auto& d=ui.diversion;
            action(HoldButton,d.captured?"BAY":"To BAY",d.captured?"Reached":f.returning?"Returning":"Turn",
                   enabled,d.captured || f.returning);
            action(LandButton,"Rejoin",d.blocked?d.blocked:"Land 07",rgb(0x08634e),d.blocked!=nullptr);
        } else {
            clearance(HoldButton,Clearance::Hold,"25 sec",button);
            clearance(LandButton,Clearance::Land,"RWY 07",enabled);
        }
        action(VectorsButton,"Vectors","HDG  ALT  SPD",button);
        return;
    }
    if (f.stage==Stage::Landed || f.stage==Stage::Departed) {
        if (traffic.rush || traffic.diversion) {
            centered(g,NextButton,251,"Runway vacated",Font::Bold,green);
        } else {
            char next[24];
            snprintf(next,sizeof(next),"Next   %s",traffic.nextCallsign(ui.selected));
            action(NextButton,next,ui.selected==Arrival?"New arrival":"New departure",enabled);
        }
        if (f.stage==Stage::Departed) action(VectorsButton,"Vectors","HDG  ALT  SPD",button);
        else centered(g,VectorsButton,251,"Parked",Font::Bold,green);
        return;
    }
    const char* info="";
    switch (f.stage) {
        case Stage::Holding: info="Rejoin approach"; break;
        case Stage::Final:   info="Touchdown on 07"; break;
        case Stage::Waiting: info="Ready for clearance"; break;
        case Stage::Landing: info="Vacate runway 07"; break;
        case Stage::Takeoff: info="Clear runway 07"; break;
        default: break;
    }
    const Color tint=traffic.occupant()==ui.selected?amber:cyan;
    g.text(134,244,info,Font::Bold,white);
    char timer[12];
    snprintf(timer,sizeof(timer),"%ds",f.secondsLeft());
    g.text(408-g.measure(timer,Font::Title),244,timer,Font::Title,tint);
}

void bar(Canvas& g,const Controls& ui) {
    g.rect({0,MapBottom,Width,Height-MapBottom},panel);
    g.rect({0,MapBottom,Width,1},edge);
    if (ui.watching) {
        replayBar(g,ui);
        return;
    }
    if (ui.weatherPanel) {
        weatherBar(g,ui);
        return;
    }
    if (ui.radioPanel) {
        radioBar(g,ui);
        return;
    }
    if (ui.drillPanel) {
        auto start=[&](Box b,const char* title,const char* detail) {
            g.roundRect({b.x+3,b.y+5,b.w-6,42},7,b.x==0?enabled:button);
            centered(g,b,243,title,Font::Bold,white);
            centered(g,b,259,detail,Font::Small,b.x==0?white:cyan);
        };
        start(ShiftButton,ui.inShift()?"Restart":"Play shift","3 min");
        start(CrossingButton,"Crossing","Separation");
        start(RunwayButton,"Runway","Start 0:50");
        start(PracticeButton,"Practice","Free play");
        start(DivertButton,"Divert","Storm");
        closeIcon(g);
        return;
    }
    if (ui.inShift()) {
        shiftBar(g,ui.shift);
        return;
    }
    if (ui.diverting() && ui.diversion.finished()) {
        const auto& d=ui.diversion;
        const bool success=d.result==Outcome::Parked;
        const Color tint=success?green:red;
        g.rect({0,MapBottom,Width,2},tint);
        g.text(11,243,ui.mayday() && success?"Emergency resolved":d.title(),Font::Title,tint);
        char detail[48];
        if (success) snprintf(detail,sizeof(detail),ui.mayday()?"Both parked in %us":"ACA452 parked in %us",unsigned(ui.elapsed()/1000));
        else if (d.result==Outcome::PriorityMissed) snprintf(detail,sizeof(detail),"Hold WJA217, then clear AFR831");
        else if (d.result==Outcome::Timeout) snprintf(detail,sizeof(detail),"Rejoin within 90 seconds");
        else if (d.result==Outcome::Separation) snprintf(detail,sizeof(detail),"Keep flights 1000 ft apart");
        else snprintf(detail,sizeof(detail),"%s   %s",ui.traffic.flights[d.affected].callsign,
                      d.result==Outcome::Storm?"Avoid orange and red":"Climb to 3000 ft");
        g.text(11,260,detail,Font::Small,soft);
        for (Box b:{RetryButton,ExitButton})
            g.roundRect({b.x+3,225,b.w-6,42},7,b.x==RetryButton.x?enabled:button);
        centered(g,RetryButton,251,success?"Replay":"Retry",Font::Bold,white);
        centered(g,ExitButton,251,"Practice",Font::Bold,white);
        return;
    }
    if (ui.showSpacing()) {
        g.rect({0,MapBottom,Width,2},red);
        g.text(12,243,"Arrivals too close",Font::Title,white);
        g.text(12,260,"Runway needs 16 seconds",Font::Body,soft);
        g.roundRect({SpaceButton.x+4,225,SpaceButton.w-10,42},7,enabled);
        centered(g,SpaceButton,243,"Hold JBU624",Font::Bold,white);
        centered(g,SpaceButton,259,"Two more laps  /  +50s",Font::Small,white);
        return;
    }
    if (ui.count) {
        g.text(12,243,"Choose",Font::Bold,white);
        g.text(12,260,"flight",Font::Body,soft);
        for (int i=0;i<ui.count;++i) {
            Box b=ui.choiceBox(i);
            int id=ui.options[i];
            g.roundRect({b.x+3,b.y+5,b.w-6,42},7,button);
            centered(g,b,252,ui.traffic.flights[id].callsign,Font::Title,colors[id]);
        }
        closeIcon(g);
        return;
    }
    if (ui.mayday() && !ui.dragging) {
        maydayBar(g,ui);
        return;
    }
    if (ui.selected<0) {
        for (int i=0;i<FlightCount;++i) {
            int x=i*160;
            const auto& f=ui.traffic.flights[i];
            if (i) g.rect({x,230,1,32},edge);
            stripIcon(g,x+23,i);
            g.text(x+43,243,f.callsign,Font::Title,white);
            if (f.remainingMs) {
                char status[24];
                snprintf(status,sizeof(status),"%s %ds",f.phase(),f.secondsLeft());
                g.text(x+43,260,status,Font::Body,i==ui.traffic.occupant()?amber:cyan);
            } else g.text(x+43,260,f.phase(),Font::Body,soft);
            g.line(x+143,241,x+147,246,soft,1.5f);
            g.line(x+143,251,x+147,246,soft,1.5f);
        }
        return;
    }
    g.rect({0,MapBottom,Width,2},ui.dragging?green:cyan);
    if (ui.edit!=Field::None || ui.dragging) {
        commandBar(g,ui);
        return;
    }
    const Flight& f=ui.traffic.flights[ui.selected];
    closeIcon(g);
    if ((ui.selected!=Overflight || ui.traffic.rush) && !ui.vectors) {
        runwayBar(g,ui);
        return;
    }
    char number[20];
    g.text(12,243,f.callsign,Font::Title,white);
    snprintf(number,sizeof(number),"Turning %03d",f.heading());
    const char* hint=f.returning?"Auto return":f.heading()!=f.targetHeading?number:"Drag to steer";
    g.text(12,260,hint,Font::Body,soft);
    const char* captions[]={"HDG","ALT / FT","SPD / KT"};
    const int values[]={f.targetHeading,f.targetAltitude,f.targetSpeed};
    for (int i=0;i<3;++i) {
        int x=ValuesX+i*ValueWidth;
        bool locked=i==0 && f.returning;
        g.roundRect({x+3,225,ValueWidth-6,42},7,locked?panel:button);
        g.text(x+13,241,captions[i],Font::Small,soft);
        snprintf(number,sizeof(number),i==0?"%03d":"%d",values[i]);
        g.text(x+13,261,number,Font::Title,locked?soft:white);
        if (i==0) g.circle(x+49,250,2,locked?soft:white,1.3f);
        if (!locked) {
            g.line(x+81,242,x+85,246,cyan,1.5f);
            g.line(x+81,250,x+85,246,cyan,1.5f);
        }
    }
}

void route(Canvas& g,const Controls& ui) {
    const Flight& f=ui.traffic.flights[ui.selected];
    Point start=f.pos;
    if (f.stage==Stage::Landed) return;
    if (f.stage==Stage::Ready || f.stage==Stage::Waiting) {
        // The dashed departure path is only a proposal until cleared.
        for (int i=0;i<2;++i) g.line(201-i*6,155-i*5,198-i*6,152-i*5,cyan,1.8f);
        for (int i=0;i<12;++i) {
            const float x=188+i*9.f, y=145-i*4.f;
            g.line(x,y,x+4.5f,y-2,cyan,1.8f);
        }
        g.circle(296,97,4,cyan,1.6f);
        return;
    }
    const bool preview=ui.dragging || ui.edit==Field::Heading;
    const Color color=preview?(ui.diversion.preview.active()?red:green):cyan;
    for (int i=0;i<Controls::PathSize;++i) {
        Point p=ui.path[i];
        if (i%4<2) {
            if (ui.weather) g.line(start.x,start.y,p.x,p.y,panel,4);
            g.line(start.x,start.y,p.x,p.y,color,preview?2.3f:1.8f);
        }
        start=p;
    }
    g.circle(start.x,start.y,4,color,1.6f);
    if (preview) {
        // A straight bearing guide stays visible even when the projected
        // turn is tight or the pilot will soon reach the sector boundary.
        const float a=(ui.draft-90)*0.01745329252f;
        const float c=cosf(a),s=sinf(a);
        const Point tip{f.pos.x+49*c,f.pos.y+49*s};
        g.line(f.pos.x+21*c,f.pos.y+21*s,tip.x,tip.y,color,1.3f);
        for (int side : {-1,1})
            g.line(tip.x,tip.y,tip.x-6*c+side*4*s,tip.y-6*s-side*4*c,color,2);
    }
}

void drawConflict(Canvas& g,const Controls& ui) {
    const Conflict& c=ui.conflict;
    const Point p=c.point;
    const Color tint=c.urgent()?red:amber;
    for (int id : {c.first,c.second}) {
        const Point start=ui.traffic.flights[id].pos;
        const float dx=start.x-p.x, dy=start.y-p.y;
        const float dist=sqrtf(dx*dx+dy*dy);
        for (float d=15;d<dist-15;d+=10) {
            const float t=d/dist,u=(d+5)/dist;
            if (ui.weather) g.line(p.x+t*dx,p.y+t*dy,p.x+u*dx,p.y+u*dy,panel,4);
            g.line(p.x+t*dx,p.y+t*dy,p.x+u*dx,p.y+u*dy,tint,1.8f);
        }
    }
    const float radius=11+1.5f*sinf(ui.traffic.ms*0.006f);
    g.circle(p.x,p.y,radius,panel,4);
    g.circle(p.x,p.y,radius,tint,1.8f);
    g.dot(p.x,p.y,8,panel);
    warning(g,int(p.x),int(p.y),tint);
}

void aircraft(Canvas& g,const Controls& ui,int id,bool active) {
    const auto& f=ui.traffic.flights[id];
    const Point p=f.pos;
    const bool emergency=ui.mayday() && id==Overflight && f.stage!=Stage::Landed;
    Color tint=emergency?red:active?cyan:colors[id];
    for (int k=0;k<f.trailCount;++k) {
        Point prev=f.trail[k];
        g.dot(prev.x,prev.y,1.9f-0.22f*k,tint);
    }
    const Box b=ui.labels[id];
    float x=roundf(p.x),y=roundf(p.y);
    float dx=b.x+b.w*0.5f-x,dy=b.y+b.h*0.5f-y;
    float d=sqrtf(dx*dx+dy*dy);
    g.line(x+dx*13/d,y+dy*13/d,x+dx,y+dy,tint);
    if (active) {
        int r=16+int(roundf(1.5f*sinf(ui.traffic.ms*0.006f)));
        for (int a : {-1,1}) for (int side : {-1,1}) {
            g.line(x+a*r,y+side*r,x+a*(r-6),y+side*r,cyan,2);
            g.line(x+a*r,y+side*r,x+a*r,y+side*(r-6),cyan,2);
        }
    }
    const float scale=f.stage==Stage::Ready || f.stage==Stage::Waiting ? 0.78f : 1.f;
    jet(g,p,f.angle,scale*1.18f,rgb(0x061522));
    jet(g,p,f.angle,scale,tint);

    const Color border=emergency?red:ui.conflict.involves(id)?(ui.conflict.urgent()?red:amber):
                       active?cyan:rgb(0x3b5971);
    g.roundRect(b,5,border);
    g.roundRect({b.x+1,b.y+1,b.w-2,b.h-2},4,active?rgb(0x0e3950):rgb(0x091c30));
    g.rect({b.x+1,b.y+4,3,b.h-8},f.lowFuel?amber:tint);
    g.text(b.x+9,b.y+14,f.callsign,Font::Bold,white);
    if (emergency || f.lowFuel) warning(g,b.x+76,b.y+9,emergency?red:amber);
    char details[22];
    if (emergency && !ui.traffic.priorityCleared) snprintf(details,sizeof(details),"MAYDAY");
    else if (emergency) snprintf(details,sizeof(details),"%s %ds",
                                f.stage==Stage::Final?"Final":"Rollout",f.secondsLeft());
    else if (f.lowFuel && ui.traffic.rush) snprintf(details,sizeof(details),"LOW FUEL");
    else if (f.stage==Stage::Landed) snprintf(details,sizeof(details),"Parked");
    else if (!f.airborne()) snprintf(details,sizeof(details),"GND %dkt",f.speedKt);
    else snprintf(details,sizeof(details),"%d' %dkt",f.altitudeFt,f.speedKt);
    g.text(b.x+9,b.y+29,details,Font::Small,f.lowFuel?amber:soft);
}
} // namespace

void Screen::begin() {
    Canvas background(map,nullptr,bench.modes());
    drawMap(background);
    mapScenario=0;
    invalid=true;
}

void Screen::paint(Controls& ui, bool drawHeader, bool drawBar, bool hintOnly) {
    if (ui.page!=visible) {
        invalid=true;
        visible=ui.page;
        reportVisible=false;
    }
    if (ui.page!=Page::Radar) {
        changed=Damage{};
        const bool home=ui.page==Page::Home;
        // Follow every frame during the climb, then halve the work at idle.
        const uint32_t ms=ui.homeMs<IntroMs?ui.homeMs:IntroMs+(ui.homeMs-IntroMs)/60*60;
        if (invalid || shownChoice!=ui.choice) {
            Canvas full(frame,nullptr,bench.modes());
            drawMenu(full,ui);
            changed.mark(0,0,Width,Height);
            previous=Damage{};
            shownChoice=ui.choice;
            invalid=false;
            if (!home) return;
            // Reuse the radar buffer for the sky, including the last partial tile.
            constexpr int rows=(PortTab.y+Damage::tile-1)/Damage::tile*Damage::tile;
            memcpy(map,frame,rows*Width*sizeof(Color));
            mapScenario=-1;
        } else {
            if (!home || ms==shownSkyMs) return;
            previous.visit([&](Box b) {
                for (int y=b.y;y<b.y+b.h;++y) {
                    const int i=y*Width+b.x;
                    memcpy(frame+i,map+i,b.w*sizeof(Color));
                }
            });
            changed=previous;
            previous=Damage{};
        }
        shownSkyMs=ms;
        Canvas sky(frame,&previous,bench.modes());
        sky.clip(0,PortTab.y);
        animateSky(sky,ui.choice,ms);
        for (int i=0;i<Damage::bands;++i) changed.bits[i]|=previous.bits[i];
        return;
    }
    if (ui.shiftPaused() || ui.lesson==5 || ui.result.finished()) {
        changed=Damage{};
        if (reportVisible && !invalid && !drawBar) return;
        Canvas full(frame,nullptr,bench.modes());
        if (ui.shiftPaused()) pauseMenu(full,ui);
        else if (ui.lesson) lessonPrompt(full,ui.lesson);
        else drawDrillResult(full,ui.result);
        changed.mark(0,0,Width,Height);
        reportVisible=true;
        invalid=false;
        return;
    }
    if (ui.inShift() && ui.shift.finished()) {
        changed=Damage{};
        if (reportVisible && !invalid) return;
        const Shift& s=ui.shift;
        Canvas full(frame,nullptr,bench.modes());
        const int best=s.seed?ui.career.randomBest[s.scenario]:ui.career.best[s.scenario];
        drawReport(full,{s.score(),s.completed,s.delaySeconds,s.conflicts,s.headline(),s.advice(),
                         s.scenario,best,ui.personalBest,ui.storageOK,s.seed!=0});
        changed.mark(0,0,Width,Height);
        reportVisible=true;
        invalid=false;
        return;
    }
    if (reportVisible) {
        reportVisible=false;
        invalid=true;
    }
    if (ui.lesson && !invalid && !drawBar && shownLesson==ui.lesson) {
        changed=Damage{};
        return;
    }
    if (shownLesson!=ui.lesson) {
        shownLesson=ui.lesson;
        invalid=true;
    }
    const int scenario=ui.inShift()?ui.shift.scenario:0;
    if (scenario!=mapScenario) {
        Canvas background(map,nullptr,bench.modes());
        drawMap(background,scenario);
        mapScenario=scenario;
        invalid=true;
    }
    ui.layout();
    // Restore only the old symbols. Tiles at the edges share rows with the
    // status and command bars, so clip the restore to the map.
    if (invalid) {
        previous.mark(0,0,Width,Height);
        drawHeader=drawBar=true;
        invalid=false;
    }
    // Composite only the tile runs uncovered by moving aircraft or by
    // the current weather scan. Never write weather into the static map.
    weather.update(ui.weatherTime(ui.weatherAhead?ForecastMs:0),ui.weather,previous,scenario);
    const auto renderer=bench.rows[Benchmarks::WeatherScan].fast?WxRenderer::Hybrid:WxRenderer::Cpp;
    previous.visit([&](Box b) {
        weather.restore(frame,map,b,renderer,bench.rows[Benchmarks::Restore].fast);
    });
    changed=previous;
    previous=Damage{};
    Canvas g(frame,&previous,bench.modes());
    g.clip(MapTop,MapBottom);
    const int selected=ui.selected;
    const int occupied=ui.inShift()?ui.shift.occupant():ui.traffic.occupant();
    if (ui.traffic.inspecting()) {
        runwayResponse(g,ui.elapsed()-PriorityTouchdownMs-RunwayMs);
    } else if (ui.inShift() || occupied>=0 || ui.traffic.flights[Arrival].stage==Stage::Final ||
        ui.traffic.flights[Overflight].stage==Stage::Final) {
        Color edgeLights=occupied>=0?amber:cyan;
        const auto& hazard=ui.inShift()?ui.shift.warning:ui.conflict;
        if (hazard.kind==Risk::Departure || hazard.kind==Risk::Spacing)
            edgeLights=hazard.urgent()?red:amber;
        for (int s : {-1,1}) {
            for (int i=0;i<=10;++i) {
                const auto p=scenario>=2?lake::field(-59+11.8f*i,s*6.6f):
                    Point{188+10.8f*i+s*2.7f,145-4.8f*i+s*6.f};
                g.dot(p.x,p.y,1.5f,edgeLights);
            }
        }
    }
    if (ui.inShift()) {
        shiftMap(g,ui);
    } else {
        const auto& d=ui.diversion;
        const bool preview=ui.dragging || ui.edit==Field::Heading;
        const Threat& threat=preview?d.preview:d.risk;
        if (ui.diverting()) diversionMap(g,ui.traffic.flights[Arrival].stage==Stage::Approach,d.captured,
            (d.finished()?d.result:threat.kind)==Outcome::Terrain);
        if (selected>=0 && !d.finished()) route(g,ui);
        if (ui.diverting() && !d.finished() && threat.active() && !ui.conflict.active()) {
            const auto p=threat.point;
            const Color tint=preview || threat.seconds<=10?red:amber;
            g.dot(p.x,p.y,9,panel);
            g.circle(p.x,p.y,9,tint,1.6f);
            warning(g,int(p.x),int(p.y),tint);
        }
        if (ui.conflict.active()) drawConflict(g,ui);
        for (int i=0;i<FlightCount;++i)
            if (i!=selected) aircraft(g,ui,i,false);
        if (selected>=0) aircraft(g,ui,selected,true);
    }
    if (ui.drillPanel) {
        homeShortcut(g,ui.inShift());
        maydayMenu(g);
    }
    for (int i=0;i<Damage::bands;++i) changed.bits[i]|=previous.bits[i];
    Canvas chrome(frame,nullptr,bench.modes());
    const bool radioChanged=radioRevision!=ui.com.revision;
    radioRevision=ui.com.revision;
    if (ui.watching && drawBar) drawHeader=true;
    if (drawHeader || ui.runwayChanged || radioChanged) {
        header(chrome,ui);
        changed.mark(0,0,drawHeader || ui.runwayChanged?Width:135,MapTop);
    }
    const bool vectorPreview=ui.diverting() && (ui.dragging || ui.edit==Field::Heading);
    if (drawBar || ui.runwayChanged || (radioChanged && ui.radioPanel) || vectorPreview) {
        bar(chrome,ui);
        const bool hint=hintOnly && !ui.runwayChanged && !ui.radioPanel && !ui.weatherPanel && !vectorPreview;
        changed.mark(0,MapBottom,hint?ValuesX:Width,Height);
    }
    if (ui.lesson) {
        lessonPrompt(chrome,ui.lesson);
        changed.mark(0,0,Width,69);
        changed.mark(0,MapBottom,Width,Height);
    }
    // A single tile row keeps progress smooth between countdown updates.
    if (!ui.inShift() && !ui.mayday() && !ui.diversion.finished() && !ui.radioPanel && !ui.drillPanel && !ui.weatherPanel && !ui.showSpacing() &&
        selected>=0 && ui.traffic.flights[selected].remainingMs) {
        const auto& f=ui.traffic.flights[selected];
        const Color tint=ui.traffic.occupant()==selected?amber:cyan;
        chrome.rect({134,251,274,5},panel);
        chrome.roundRect({134,251,274,5},2,edge);
        chrome.roundRect({134,251,3+int(f.progress()*271),5},2,tint);
        changed.mark(134,251,408,256);
    }
}

namespace {
void frameUpdates(Canvas& g,const Benchmarks& bench) {
    using Status=Benchmarks::Status;
    const auto& tiles=bench.tiles;
    const auto& restore=bench.rows[Benchmarks::Restore];
    const auto heading=[&](int y,const char* title,Status status,const char* detail) {
        g.text(12,y,title,Font::Bold,white);
        const bool error=status==Status::Mismatch || status==Status::NoMemory;
        const char* hint=status==Status::NoMemory?"Low PSRAM":
                         status==Status::Mismatch?"Mismatch":detail;
        g.text(468-Canvas::measure(hint,Font::Body),y,hint,Font::Body,error?amber:soft);
    };
    const auto button=[&](Box b,const char* name,bool selected,Status status,uint32_t us) {
        g.roundRect(b,7,selected?cyan:edge);
        g.roundRect({b.x+2,b.y+2,b.w-4,b.h-4},5,selected?rgb(0x104658):rgb(0x142d40));
        centered(g,b,b.y+21,name,Font::Bold,selected?cyan:white);
        char time[24];
        snprintf(time,sizeof(time),"%lu us",(unsigned long)us);
        const char* value=status==Status::Matched?time:Weather::hasAssembly()?"Tap to test":"Board only";
        centered(g,b,b.y+b.h-10,value,Font::Body,white);
    };
    char detail[48];
    if (tiles.status==Status::Matched)
        snprintf(detail,sizeof(detail),"Smart sent %u of %u tiles",tiles.sent,tiles.total);
    else snprintf(detail,sizeof(detail),"%s transfers",bench.rows[Benchmarks::Display].fast?"Packed":"Standard");
    heading(53,"Display tiles",tiles.status,detail);
    constexpr const char* names[]={"Send all","Smart C++","Smart ASM"};
    for (int i=0;i<3;++i)
        button(tileChoice(i),names[i],tiles.mode==TileMode(i),tiles.status,tiles.us[i]);
    heading(151,"Map + weather",restore.status,bench.rows[Benchmarks::WeatherScan].fast?"Weather ASM":"Weather C++");
    button(restoreChoice(false),"Separate",!restore.fast,restore.status,restore.baseUs);
    button(restoreChoice(true),"Combined",restore.fast,restore.status,restore.fastUs);
}
} // namespace

void Screen::benchmarkPanel(bool updates) {
    invalid=true;
    Canvas g(frame);
    g.rect({0,0,Width,Height},panel);
    g.text(12,23,updates?"Frame updates":"Renderer benchmarks",Font::Title,white);
    g.text(282,22,"Microseconds  /  lower is faster",Font::Small,soft);
    constexpr const char* labels[]={"Weather","Graphics","Text","Display"};
    constexpr const char* units[]={"Full overlay","Shapes & edges","Labels & scores","Five tile runs"};
    using Status=Benchmarks::Status;
    if (updates) frameUpdates(g,bench);
    else for (int i=0;i<=Benchmarks::Display;++i) {
        const auto& result=bench.rows[i];
        const bool display=i==Benchmarks::Display;
        const int y=benchChoice(i,false).y;
        g.text(12,y+17,labels[i],Font::Bold,white);
        const bool failed=result.status==Status::Mismatch || result.status==Status::NoMemory;
        const char* hint=result.status==Status::NoMemory?"Low PSRAM":
                         result.status==Status::Mismatch?(display?"Byte mismatch":"Draw mismatch"):units[i];
        g.text(12,y+33,hint,Font::Small,failed?amber:soft);
        for (bool fast:{false,true}) {
            const Box b=benchChoice(i,fast);
            const bool selected=fast==result.fast;
            g.roundRect(b,7,selected?cyan:edge);
            g.roundRect({b.x+2,b.y+2,b.w-4,b.h-4},5,selected?rgb(0x104658):rgb(0x142d40));
            const char* mode=display?(fast?"Packed":"Standard"):(fast?"ASM":"C++");
            g.text(b.x+10,y+26,mode,Font::Bold,selected?cyan:white);
            char time[20];
            const char* value=Weather::hasAssembly()?"Test":"Board only";
            if (result.status==Status::Matched) {
                snprintf(time,sizeof(time),"%lu",(unsigned long)(fast?result.fastUs:result.baseUs));
                value=time;
            }
            g.text(b.x+b.w-10-Canvas::measure(value,Font::Body),y+26,value,Font::Body,white);
        }
    }
    g.roundRect(TouchButton,7,rgb(0x21465b));
    centered(g,TouchButton,250,"Touch check",Font::Bold,white);
    g.roundRect(BenchPageButton,7,rgb(0x21465b));
    centered(g,BenchPageButton,250,updates?"Renderers":"Frame updates",Font::Bold,white);
    g.roundRect(ResumeButton,7,rgb(0x066885));
    centered(g,ResumeButton,250,"Back to radar",Font::Bold,white);
}

void Screen::testPattern(int target, uint32_t heap, uint32_t psram, bool closePair, bool inShift) {
    invalid=true;
    Canvas g(frame);
    g.rect({0,0,Width,Height},panel);
    g.text(60,27,"Display & touch",Font::Title,white);
    g.roundRect(BenchButton,7,rgb(0x066885));
    centered(g,BenchButton,27,"Benchmarks",Font::Bold,white);
    constexpr Color swatches[]={rgb(0xff0000),rgb(0x00ff00),rgb(0x0000ff),
        cyan,rgb(0xff00ff),rgb(0xffff00),white,rgb(0x808080),rgb(0)};
    for (int i=0;i<9;++i) g.rect({60+i*40,47,40,26},swatches[i]);
    for (int i=0;i<360;++i) g.rect({60+i,75,1,9},rgb(uint32_t(255*i/359)*0x010101));
    for (int i=0;i<5;++i) {
        Point p=Targets[i];
        Color c=i==target ? cyan : i<target ? green : edge;
        g.circle(p.x,p.y,19,c,2);
        g.line(p.x-10,p.y,p.x+10,p.y,c);
        g.line(p.x,p.y-10,p.x,p.y+10,c);
    }
    char text[80];
    auto centerText=[&](int y,const char* s,Color c) {
        g.text((Width-g.measure(s,Font::Bold))/2,y,s,Font::Bold,c);
    };
    using Status=Benchmarks::Status;
    const auto& wxBench=bench.rows[Benchmarks::WeatherScan];
    auto renderer=[&](Box b,bool fast,const char* name,uint32_t us) {
        const bool active=fast==wxBench.fast;
        const bool available=Weather::hasAssembly();
        g.roundRect(b,8,active?cyan:edge);
        g.roundRect({b.x+2,b.y+2,b.w-4,b.h-4},6,active?rgb(0x104658):rgb(0x142d40));
        const char* detail=available?"Tap to compare":"ESP32-S3 only";
        if (wxBench.status==Status::Matched) {
            snprintf(text,sizeof(text),"%lu us / scan",(unsigned long)us);
            detail=text;
        } else if (wxBench.status==Status::Mismatch) detail="Pixel mismatch";
        else if (wxBench.status==Status::NoMemory) detail="Low PSRAM";
        g.text(b.x+(b.w-g.measure(name,Font::Bold))/2,b.y+21,name,Font::Bold,active?cyan:white);
        g.text(b.x+(b.w-g.measure(detail,Font::Body))/2,b.y+42,detail,Font::Body,
               wxBench.status==Status::Mismatch || wxBench.status==Status::NoMemory?amber:soft);
    };
    renderer(WxCppButton,false,"WX C++",wxBench.baseUs);
    renderer(WxAsmButton,true,"WX ASM",wxBench.fastUs);
    if (target<5) snprintf(text,sizeof(text),"Tap the cyan target  %d / 5",target+1);
    else snprintf(text,sizeof(text),"All five targets passed");
    centerText(183,text,target<5?white:green);
    snprintf(text,sizeof(text),"Heap %lu KiB    PSRAM %lu KiB free",
             (unsigned long)(heap/1024),(unsigned long)(psram/1024));
    centerText(208,text,soft);
    auto button=[&](Box b,const char* label,Color color) {
        g.roundRect(b,8,color);
        g.text(b.x+(b.w-g.measure(label,Font::Bold))/2,b.y+27,label,Font::Bold,white);
    };
    button(SpeakerButton,"Test speaker",rgb(0x066885));
    if (!inShift) button(PairButton,closePair?"Restart":"Close pair",rgb(0x21465b));
    button(BackButton,"Back to radar",rgb(0x21465b));
}
} // namespace atc
