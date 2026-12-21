#include "ShiftLabels.h"
#include "../simulation/Airfield.h"

namespace atc {
void layoutShift(const Shift& s,Pose* poses,Box* labels,LabelTrack* tracks) {
    LabelTarget targets[ShiftCount];
    int count=0;
    // Reserve separate taxi positions for each departure. Move back from
    // the entrance while the runway or its warning ring is in use.
    const bool back=s.occupant()>=0 || s.warning.kind==Risk::Departure;
    auto add=[&](int id,int dx,int dy) {
        const Point p=poses[id].pos;
        targets[count++]={id,s.booking(id).code,int(p.x+0.5f),int(p.y+0.5f),dx,dy};
    };
    for (int id=0;id<ShiftCount;++id) {
        const auto& f=s.flights[id];
        if (!f.visible()) {
            poses[id]={};
            labels[id]={};
            if (tracks) tracks[id]={};
            continue;
        }
        poses[id]=s.pose(id);
        if (f.state==State::Ready || f.state==State::Queued) {
            if (s.atLake()) {
                if (count || back) poses[id].pos=lake::field(-35+43*count,24);
                add(id,24,22-25*count);
            } else {
                if (count || back) poses[id].pos={215.f+40*count,167.f-18*count};
                if (count) add(id,106-40*count,15-26*count);
                else add(id,24,16);
            }
        }
    }
    for (int id=0;id<ShiftCount;++id) {
        const auto& f=s.flights[id];
        if (!f.arriving() && f.state!=State::Rolling) continue;
        if (s.atLake() && !s.booking(id).departure) {
            if (id==FuelFlight) add(id,24,-42);
            else add(id,-110,8);
        } else if (s.booking(id).departure) add(id,24,16);
        else if (id==FuelFlight || poses[id].pos.y<90) add(id,30,-43);
        else add(id,-20,-64);
    }
    arrangeLabels(targets,count,labels,tracks,s.ms,s.warning.active()?&s.warning.point:nullptr,
                  nullptr,0,s.atLake());
}
} // namespace atc
