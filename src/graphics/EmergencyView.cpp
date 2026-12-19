#include "EmergencyView.h"
#include <cstdio>

namespace atc {
namespace {
constexpr Color panel=rgb(0x091b2d),white=rgb(0xf1f8ff),soft=rgb(0xaec4d7);
constexpr Color red=rgb(0xff7275),amber=rgb(0xffc070),green=rgb(0x60e5b1);
constexpr Color cyan=rgb(0x40dcff),danger=rgb(0x521d2e),standby=rgb(0x14293c);

void center(Canvas& g,int x,int y,const char* text,Font font,Color color) {
    g.text(x-g.measure(text,font)/2,y,text,font,color);
}

void slot(Canvas& g,const Controls& ui,int id,int left) {
    const Flight& flight=ui.traffic.flights[id];
    const Dispatch order=ui.dispatch(id);
    Color fill=rgb(0x066885),ink=white;
    char status[24];
    const char* label=nullptr;
    switch (order) {
        case Dispatch::HoldShort: label="Hold short"; fill=rgb(0x864924); break;
        case Dispatch::Priority:  label="Land 07"; fill=rgb(0xae3545); break;
        case Dispatch::ToBay:     label="To BAY"; break;
        case Dispatch::HoldBay:   label="Hold 25s"; break;
        case Dispatch::Rejoin:    label="Rejoin 07"; fill=rgb(0x08634e); break;
        case Dispatch::Launch:    label="Take off"; break;
        case Dispatch::None:
            fill=standby;
            ink=soft;
            if (id==Overflight && !ui.traffic.priorityCleared) label="Hold WJA217 first";
            else if (flight.stage==Stage::Waiting) label="Holding short";
            else if (flight.remainingMs) {
                snprintf(status,sizeof(status),"%s %ds",flight.phase(),flight.secondsLeft());
                label=status;
            } else if (id==Arrival && flight.stage==Stage::Approach)
                label=flight.returning?"Auto return":ui.bayAssigned && !ui.diversion.captured?
                    "Via BAY":ui.diversion.blocked;
            else if (id==Departure && flight.stage==Stage::Ready) label="Stand by";
            else label=flight.phase();
            break;
    }
    g.roundRect({left+3,224,154,44},7,fill);
    const bool ready=order!=Dispatch::None;
    center(g,left+80,240,flight.callsign,Font::Small,ready?white:soft);
    center(g,left+80,259,label?label:"Stand by",Font::Bold,ink);
    if (ready) {
        g.line(left+136,240,left+141,245,ink,1.8f);
        g.line(left+141,245,left+136,250,ink,1.8f);
    }
}
} // namespace

void maydayMenu(Canvas& g) {
    g.rect(MaydayButton,panel);
    g.roundRect({4,170,472,46},7,rgb(0x402134));
    g.roundRect({12,176,34,34},8,rgb(0xa62e45));
    g.rect({26,182,6,22},white);
    g.rect({18,190,22,6},white);
    g.text(58,190,"Mayday",Font::Title,white);
    g.text(58,207,"Priority landing and runway inspection",Font::Body,rgb(0xffc6c6));
    g.text(378,198,"RWY 07",Font::Bold,white);
    g.line(452,187,458,193,red,2);
    g.line(458,193,452,199,red,2);
}

void maydayHeader(Canvas& g,const Controls& ui) {
    const Traffic& t=ui.traffic;
    const Flight& a=t.flights[Arrival];
    const Flight& priority=t.flights[Overflight];
    const Diversion& d=ui.diversion;
    const char* top="07 open";
    const char* hint="Rejoin ACA452";
    Color ink=green;
    int seconds=0;
    if (d.finished()) {
        const bool success=d.result==Outcome::Parked;
        top=success?"Both parked":"Drill stopped";
        ink=success?green:red;
        hint=success?"Runway 07 clear":d.title();
    } else if (!t.priorityCleared) {
        top="MAYDAY";
        ink=red;
        hint=t.flights[Departure].stage==Stage::Ready?"Hold WJA217 short":"Clear AFR831 to land";
        seconds=int((PriorityDeadlineMs-t.ms+999)/1000);
    } else if (t.inspecting()) {
        top="07 CLOSED";
        hint="Runway inspection";
        ink=red;
        seconds=int((ReopenMs-t.ms+999)/1000);
    } else if (d.risk.active()) {
        top=d.risk.kind==Outcome::Terrain?"Terrain ahead":"Storm ahead";
        hint=t.flights[d.risk.id].callsign;
        seconds=d.risk.seconds;
        ink=seconds<=10?red:amber;
    } else if (priority.stage!=Stage::Landed) {
        top=priority.stage==Stage::Final?"Priority 07":"07 busy";
        hint=d.captured?"AFR831 rollout":ui.bayAssigned?"ACA452 via BAY":"Send ACA452 via BAY";
        ink=amber;
        seconds=priority.secondsLeft();
    } else if (a.stage==Stage::Final || a.stage==Stage::Landing) {
        top=a.stage==Stage::Final?"Final 07":"Rollout 07";
        hint=a.callsign;
        seconds=a.secondsLeft();
    } else if (t.occupant()==Departure) {
        top="07 busy";
        hint="WJA217 departing";
        ink=amber;
        seconds=t.flights[Departure].secondsLeft();
    } else if (a.stage==Stage::Holding) {
        hint="ACA452 holding";
        seconds=a.secondsLeft();
    } else if (!d.captured) {
        hint="Reach BAY first";
    } else if (d.blocked) {
        hint=d.blocked;
        ink=amber;
    }
    g.roundRect({193,2,180,26},5,ink==red?danger:ink==amber?rgb(0x453320):rgb(0x0a3737));
    g.text(201,13,top,Font::Bold,ink);
    g.text(201,25,hint,Font::Small,white);
    if (seconds) {
        char number[16];
        snprintf(number,sizeof(number),"%ds",seconds);
        g.text(367-g.measure(number,Font::Title),20,number,Font::Title,ink);
    }
}

void maydayBar(Canvas& g,const Controls& ui) {
    g.rect({0,MapBottom,Width,2},ui.traffic.inspecting()?red:cyan);
    slot(g,ui,Departure,0);
    slot(g,ui,Overflight,160);
    slot(g,ui,Arrival,320);
}
} // namespace atc
