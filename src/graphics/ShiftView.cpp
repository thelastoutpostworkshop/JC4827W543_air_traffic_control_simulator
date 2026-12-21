#include "ShiftView.h"
#include "../simulation/Airfield.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace atc {
namespace {
constexpr Color cyan=rgb(0x40dcff),white=rgb(0xf1f8ff),soft=rgb(0xaec4d7);
constexpr Color green=rgb(0x60e5b1),amber=rgb(0xffc070),red=rgb(0xff696d);
constexpr Color edge=rgb(0x28465e),navy=rgb(0x091b2d),button=rgb(0x15374e);
constexpr Color enabled=rgb(0x066885);
int seconds(uint32_t time) { return int((time+999)/1000); }
void center(Canvas& g,Box b,int baseline,const char* text,Font font,Color color) {
    g.text(b.x+(b.w-g.measure(text,font))/2,baseline,text,font,color);
}
void clockText(char* text,size_t size,uint32_t time) {
    snprintf(text,size,"%u:%02u",unsigned(time/60000),unsigned(time/1000%60));
}
const char* status(const ShiftFlight& f,bool lake) {
    switch (f.state) {
        case State::Ready: return "Ready";
        case State::Queued: return "Queued";
        case State::Inbound: return f.lowFuel?"Low fuel":"Inbound";
        case State::Cleared: return "Cleared";
        case State::Rolling: return lake?"On 12":"On 07";
        default: return "";
    }
}
void passMarker(Canvas& g,const Shift& s) {
    const int wait=seconds(s.passWait());
    const Color ink=wait?amber:cyan;
    constexpr Point p=lake::Gate;
    char text[20]="PASS";
    if (wait) snprintf(text,sizeof(text),"PASS  %ds",wait);
    const Box badge=lake::Badge;
    g.roundRect(badge,5,ink);
    g.roundRect({badge.x+1,badge.y+1,badge.w-2,badge.h-2},4,wait?rgb(0x502d21):navy);
    center(g,badge,badge.y+14,text,Font::Small,ink);
    g.line(p.x,badge.y+badge.h,p.x,p.y-7,ink,1.5f);
    g.dot(p.x,p.y,8,navy);
    g.circle(p.x,p.y,7,ink,2);
    if (wait) {
        g.line(p.x-3,p.y-3,p.x+3,p.y+3,amber,2);
        g.line(p.x-3,p.y+3,p.x+3,p.y-3,amber,2);
    } else g.dot(p.x,p.y,2,ink);
}

void track(Canvas& g,const Controls& ui,int i) {
    const Shift& s=ui.shift;
    const auto& f=s.flights[i];
    const Pose& pose=ui.poses[i];
    const Box b=ui.shiftLabels[i];
    const bool active=i==s.focus;
    Color tint=f.lowFuel?amber:f.state==State::Rolling?green:
               s.booking(i).departure?rgb(0xb9acff):cyan;
    const bool hazard=s.warning.involves(i);
    const Color outline=hazard?(s.warning.urgent()?red:amber):active?cyan:rgb(0x42617b);
    const float x=pose.pos.x,y=pose.pos.y;
    const float dx=b.x+b.w/2-x,dy=b.y+b.h/2-y;
    const float d=std::max(1.f,sqrtf(dx*dx+dy*dy));
    g.line(x+dx*13/d,y+dy*13/d,x+dx,y+dy,tint);
    if (active) {
        const int r=16+int(roundf(1.4f*sinf(s.ms*0.006f)));
        for (int a:{-1,1}) for (int c:{-1,1}) {
            g.line(x+a*r,y+c*r,x+a*(r-6),y+c*r,cyan,2);
            g.line(x+a*r,y+c*r,x+a*r,y+c*(r-6),cyan,2);
        }
    }
    jet(g,pose.pos,pose.angle,1.14f,rgb(0x04111c));
    jet(g,pose.pos,pose.angle,0.98f,tint);
    g.roundRect(b,5,outline);
    g.roundRect({b.x+1,b.y+1,b.w-2,b.h-2},4,active?rgb(0x0e3950):rgb(0x091c30));
    g.rect({b.x+1,b.y+4,3,b.h-8},tint);
    g.text(b.x+8,b.y+14,s.booking(i).code,Font::Bold,white);
    if (f.lowFuel || hazard) warning(g,b.x+76,b.y+9,f.lowFuel?amber:outline);
    else if (f.state==State::Queued || f.state==State::Cleared) {
        g.line(b.x+70,b.y+10,b.x+73,b.y+13,green,2);
        g.line(b.x+73,b.y+13,b.x+80,b.y+6,green,2);
    }
    char info[28];
    if (f.state==State::Ready) snprintf(info,sizeof(info),"Ready");
    else if (f.lowFuel) snprintf(info,sizeof(info),"LOW FUEL");
    else {
        const uint32_t end=f.state==State::Rolling?f.entered+RunwayMs:f.due;
        snprintf(info,sizeof(info),"%s %ds",f.state==State::Inbound?"ETA":status(f,s.atLake()),seconds(end-s.ms));
    }
    g.text(b.x+8,b.y+29,info,Font::Small,f.lowFuel?amber:f.needsOrder()?white:soft);
}
}

void shiftHeader(Canvas& g,const Shift& s) {
    char line[44];
    snprintf(line,sizeof(line),"%u:%02u / 3:00",unsigned(s.ms/60000),unsigned(s.ms/1000%60));
    g.text(386,13,line,Font::Bold,white);
    g.text(386,25,s.seed?"Random":"Shift menu",Font::Small,cyan);
    g.rect({456,17,3,9},cyan);
    g.rect({462,17,3,9},cyan);
    const Conflict& w=s.warning;
    if (w.active()) {
        const Color tone=w.urgent()?red:amber;
        g.roundRect({139,1,235,27},5,w.urgent()?rgb(0x541f30):rgb(0x453320));
        warning(g,153,14,tone);
        g.text(167,13,w.kind==Risk::Spacing?"Arrivals too close":"Short final",Font::Bold,tone);
        snprintf(line,sizeof(line),"%s  /  %s",s.booking(w.first).code,s.booking(w.second).code);
        g.text(167,25,line,Font::Small,white);
        if (w.kind==Risk::Spacing) snprintf(line,sizeof(line),"%us gap",unsigned(w.gapMs/1000));
        else snprintf(line,sizeof(line),"%ds",w.seconds());
        g.text(368-g.measure(line,Font::Title),20,line,Font::Title,tone);
        return;
    }
    const int busy=s.occupant();
    g.text(196,13,s.atLake()?"RWY 12":"RWY 07",Font::Bold,busy>=0?amber:white);
    if (busy>=0) snprintf(line,sizeof(line),"%s %ds",s.booking(busy).code,
                          seconds(s.flights[busy].entered+RunwayMs-s.ms));
    else snprintf(line,sizeof(line),"OPEN");
    g.text(196,25,line,Font::Small,busy>=0?amber:green);
    g.rect({267,6,1,17},edge);
    snprintf(line,sizeof(line),"%d pts",s.score());
    g.text(279,13,line,Font::Bold,white);
    snprintf(line,sizeof(line),"%d / 7 flights",s.completed);
    g.text(279,25,line,Font::Small,soft);
}

void shiftMap(Canvas& g,const Controls& ui) {
    const Shift& s=ui.shift;
    const auto& c=s.warning;
    if (s.focus>=0) {
        const auto& f=s.flights[s.focus];
        if (f.arriving() || f.state==State::Rolling) {
            Point start=ui.poses[s.focus].pos;
            const uint32_t end=f.arriving()?f.due:f.entered+RunwayMs;
            const uint32_t horizon=std::min<uint32_t>(16000,end-s.ms);
            for (uint32_t t=500;t<=horizon;t+=500) {
                const Point p=s.pose(s.focus,t).pos;
                if (t%2000<1000) {
                    if (ui.weather) g.line(start.x,start.y,p.x,p.y,navy,4);
                    g.line(start.x,start.y,p.x,p.y,cyan,1.8f);
                }
                start=p;
            }
            g.circle(start.x,start.y,3.5f,cyan,1.5f);
        }
    }
    if (s.atLake()) passMarker(g,s);
    if (c.active()) {
        const auto p=c.point;
        const Color tint=c.urgent()?red:amber;
        for (int id:{c.first,c.second}) {
            const auto q=ui.poses[id].pos;
            const float dx=q.x-p.x,dy=q.y-p.y,len=sqrtf(dx*dx+dy*dy);
            for (float d=14;d<len-14;d+=10) {
                if (ui.weather) g.line(p.x+d*dx/len,p.y+d*dy/len,p.x+(d+5)*dx/len,p.y+(d+5)*dy/len,navy,4);
                g.line(p.x+d*dx/len,p.y+d*dy/len,p.x+(d+5)*dx/len,p.y+(d+5)*dy/len,tint,1.8f);
            }
        }
        g.dot(p.x,p.y,11,navy);
        g.circle(p.x,p.y,11+1.4f*sinf(s.ms*0.006f),tint,2);
        warning(g,int(p.x),int(p.y),tint);
    }
    for (int i=0;i<ShiftCount;++i)
        if (s.flights[i].visible() && i!=s.focus) track(g,ui,i);
    if (s.focus>=0) track(g,ui,s.focus);
}

void shiftBar(Canvas& g,const Shift& s) {
    char line[48],time[12];
    auto buttonText=[&](Box b,const char* name,const char* hint,Color fill,bool dim=false) {
        g.roundRect({b.x+3,b.y+5,b.w-6,42},7,dim?rgb(0x192b38):fill);
        center(g,b,hint?243:251,name,Font::Bold,dim?soft:white);
        if (hint) center(g,b,259,hint,Font::Small,dim?amber:rgb(0xcbeef5));
    };
    const int id=s.focus;
    if (id<0) {
        // The summary doubles as a set of tappable flight strips.
        int count=0;
        for (;count<3;++count) {
            const int best=s.strip(count);
            if (best<0) break;
            const auto& f=s.flights[best];
            const uint32_t at=f.state==State::Upcoming?s.booking(best).contact:
                              f.state==State::Rolling?f.entered:f.due;
            const int x=count*160+12;
            if (count) g.rect({x-12,230,1,32},edge);
            clockText(time,sizeof(time),at);
            const bool upcoming=f.state==State::Upcoming;
            g.text(x,243,s.booking(best).code,Font::Bold,upcoming?soft:white);
            if (f.needsOrder())
                snprintf(line,sizeof(line),"%s",f.state==State::Ready?"Ready to depart":"Needs clearance");
            else if (f.state==State::Rolling)
                snprintf(line,sizeof(line),"Runway clear in %ds",seconds(at+RunwayMs-s.ms));
            else snprintf(line,sizeof(line),"%s %s",upcoming?"Calls at":
                          s.booking(best).departure?"Launch":"Land",time);
            g.text(x,260,line,Font::Small,upcoming?soft:f.needsOrder()?cyan:green);
        }
        if (!count) {
            g.text(14,243,s.completed==ShiftCount?"All seven flights clear":"Runway clear",Font::Title,green);
            g.text(14,260,"Shift report at 3:00",Font::Body,soft);
            snprintf(line,sizeof(line),"%ds",seconds(ShiftMs-s.ms));
            g.text(458-g.measure(line,Font::Title),252,line,Font::Title,white);
        }
        return;
    }

    const auto& f=s.flights[id];
    g.rect({0,220,Width,2},f.lowFuel?amber:cyan);
    g.text(10,243,s.booking(id).code,Font::Title,white);
    if (f.arriving()) snprintf(line,sizeof(line),"%s %ds",f.state==State::Cleared?"Land":"ETA",seconds(f.due-s.ms));
    else snprintf(line,sizeof(line),"%s",status(f,s.atLake()));
    g.text(10,260,line,Font::Body,f.lowFuel?amber:soft);
    if (f.state==State::Ready) {
        const uint32_t slot=s.slot(id);
        const auto* queue=s.blocked(id,Order::Queue);
        const auto* reason=s.blocked(id,Order::Takeoff);
        const bool risky=s.warning.kind==Risk::Departure;
        if (s.booking(id).target>s.ms+BookingLeadMs) {
            clockText(time,sizeof(time),s.booking(id).target-BookingLeadMs);
            snprintf(line,sizeof(line),"Opens %s",time);
            queue=line;
        } else if (slot) clockText(time,sizeof(time),slot);
        buttonText(PlanButton,"Queue",queue?queue:time,enabled,queue!=nullptr);
        buttonText(NowButton,"Take off",reason?reason:risky?"Forces a hold":s.atLake()?"Runway 12":"Runway 07",
                   risky?rgb(0x773e28):enabled,reason!=nullptr);
    } else if (f.arriving()) {
        const char* reason=s.blocked(id,Order::Hold);
        buttonText(PlanButton,"Hold",reason?reason:"+25 seconds",button,reason!=nullptr);
        clockText(time,sizeof(time),f.due);
        const auto* blocked=s.blocked(id,Order::Land);
        const bool cleared=f.state==State::Cleared;
        if (!cleared && s.passWait() && (id!=FuelFlight || s.ms>=FuelAt)) {
            snprintf(line,sizeof(line),"PASS opens in %ds",seconds(s.passWait()));
            blocked=line;
        }
        buttonText(NowButton,cleared?"Cleared":"Land",blocked && !cleared?blocked:time,enabled,
                   blocked!=nullptr);
    } else {
        const uint32_t at=f.state==State::Rolling?f.entered+RunwayMs:f.due;
        clockText(time,sizeof(time),at);
        snprintf(line,sizeof(line),"%s %s",f.state==State::Rolling?"Runway clear at":"Launch booked for",time);
        center(g,{124,220,266,52},251,line,Font::Bold,green);
    }
    buttonText(CycleButton,s.next(id)>=0 && s.next(id)!=id?"Next":"List",nullptr,button);
}
} // namespace atc
