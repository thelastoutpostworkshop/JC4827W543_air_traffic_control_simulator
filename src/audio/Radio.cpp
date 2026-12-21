#include "Radio.h"
#include <cstdio>
#include <cstring>

namespace radio {
Wave waves[ClipCount];

int loadEmbedded() {
    int loaded=0;
    for (int i=0;i<ClipCount;++i) {
        waves[i]=parseWave(assets[i].data,assets[i].size);
        if (waves[i].frames) ++loaded;
    }
    return loaded;
}

void Radio::clear() {
    suspended=false;
    lake=false;
    speaking_=haveLast_=false;
    hazard_=Alert::None;
    warning_=false;
    caption_[0]=0;
    pending_=0;
    ++revision;
}

static bool isRequest(Call kind) {
    return kind==Call::Inbound || kind==Call::Rejoin || kind==Call::Ready || kind==Call::Contact;
}

static int priority(Call kind) {
    if (kind==Call::Mayday) return 3;
    if (kind==Call::PriorityLand) return 2;
    if (kind==Call::LowFuel) return 1;
    return 0;
}

void Radio::enqueue(Message m,bool interrupted) {
    const int rank=priority(m.kind);
    if (pending_==Capacity) {
        // Drop the oldest message in the least urgent group.
        const int lowest=priority(queue_[pending_-1].kind);
        if (rank<lowest) return;
        int drop=0;
        while (priority(queue_[drop].kind)>lowest) ++drop;
        remove(drop);
    }
    int i=0;
    while (i<pending_ && priority(queue_[i].kind)>rank) ++i;
    if (!interrupted)
        while (i<pending_ && priority(queue_[i].kind)==rank) ++i;
    for (int j=pending_;j>i;--j) queue_[j]=queue_[j-1];
    queue_[i]=m;
    ++pending_;
}

void Radio::deferCurrent() {
    if (warning_ || !speaking_ || part_==Part::Close || part_==Part::Tail) return;
    // Restart interrupted speech from the beginning, unless the pilot
    // already has a newer setting or a response to the request.
    for (int i=0;i<pending_;++i)
        if (queue_[i].who==current_.who && (isRequest(current_.kind) ||
            queue_[i].kind==current_.kind)) return;
    enqueue(current_,true);
}

void Radio::remove(int i) {
    for (++i;i<pending_;++i) queue_[i-1]=queue_[i];
    --pending_;
}

void Radio::say(const char* code,Call kind,int value) {
    int who=0;
    if (!code || value<0) return;
    while (who<PilotCount && strcmp(pilots[who].code,code)!=0) ++who;
    if (who==PilotCount) return;
    // Resolve the spoken line and its caption together before queuing. An
    // interrupted transmission keeps the same pilot and runway on resumption.
    const auto& p=pilots[who];
    Message m{Clip(who),kind,value,Clip::Count,nullptr};
    auto line=[&](Clip word,const char* caption) {
        m.word=word;
        m.caption=caption;
    };
    switch (kind) {
        case Call::Inbound: line(lake?p.lakeInbound:p.inbound,lake?"Request RWY 12":"Request landing"); break;
        case Call::Ready:   line(lake?p.lakeReady:p.ready,lake?"Ready on 12":"Ready on 07"); break;
        case Call::Hold:    line(p.hold,"Entering hold"); break;
        case Call::Rejoin:  line(p.rejoin,"Back inbound"); break;
        case Call::Land:    line(lake?p.lakeLand:p.land,lake?"Cleared on 12":"Cleared to land"); break;
        case Call::Vacated: line(p.vacated,"Runway clear"); break;
        case Call::Wait:    line(lake?p.lakeWait:p.wait,lake?"Hold short 12":"Holding short"); break;
        case Call::Takeoff: line(lake?p.lakeTakeoff:p.takeoff,lake?"Takeoff 12":"Takeoff 07"); break;
        case Call::Airborne:line(p.airborne,"Airborne"); break;
        case Call::LowFuel: line(p.lowFuel,"LOW FUEL"); break;
        case Call::Contact: line(p.contact,"Crossing"); break;
        case Call::Mayday:  line(p.priorityRequest,"MAYDAY"); break;
        case Call::PriorityLand: line(p.priorityLand,"Cleared to land"); break;
        case Call::Heading: m.word=p.heading; break;
        case Call::Altitude:m.word=p.altitude; break;
        case Call::Speed:   m.word=p.speed; break;
    }
    if (m.word==Clip::Count) return;
    if (!speaking_) {
        start(m);
        return;
    }
    // A distress call supersedes this pilot's routine transmissions.
    for (int i=pending_-1;i>=0;--i) {
        const auto& old=queue_[i];
        if (old.who!=m.who) continue;
        if (isRequest(old.kind) || old.kind==kind ||
            (kind==Call::Mayday && !priority(old.kind))) remove(i);
    }
    if (kind==Call::Mayday && !warning_ && current_.kind!=Call::Mayday) {
        if (current_.who!=m.who) deferCurrent();
        start(m);
        return;
    }
    enqueue(m);
}

void Radio::alert(Alert type,bool newEncounter) {
    // A new pair can require the same phrase. Do not cut it off mid-word.
    if (type==hazard_ && (!newEncounter || warning_ || type==Alert::None)) return;
    hazard_=type;
    if (type==Alert::None) {
        if (warning_) finish();
        return;
    }
    // A tower warning always takes the channel, including during a Mayday.
    deferCurrent();
    speaking_=warning_=true;
    index_=count_=0;
    position_=0;
    part_=Part::Open;
    const bool traffic=type==Alert::Traffic;
    append(traffic?Clip::TrafficAlert:Clip::RunwayAlert);
    snprintf(caption_,sizeof(caption_),"%s",traffic?"TRAFFIC":"RWY CONFLICT");
    ++revision;
}

void Radio::replay() {
    if (haveLast_ && !warning_) say(callsign(),current_.kind,current_.value);
}

void Radio::finish() {
    warning_=false;
    if (pending_) {
        const Message next=queue_[0];
        remove(0);
        start(next);
    } else {
        speaking_=false;
        caption_[0]=0;
        ++revision;
    }
}

void Radio::start(Message m) {
    current_=m;
    haveLast_=speaking_=true;
    ++revision;
    index_=count_=0;
    position_=0;
    part_=Part::Open;
    const auto& p=pilots[int(m.who)];
    auto digit=[&](int d) { append(Clip(int(p.digits)+d%10)); };
    if (m.kind==Call::Mayday) append(p.mayday);
    const bool request=isRequest(m.kind) || m.kind==Call::LowFuel || m.kind==Call::Mayday;
    if (request) append(m.who);
    append(m.word);
    if (m.kind==Call::Heading || m.kind==Call::Speed) {
        digit(m.value/100);
        digit(m.value/10);
        digit(m.value);
        snprintf(caption_,sizeof(caption_),m.kind==Call::Heading?"Heading %03d":"Speed %d kt",m.value);
    } else if (m.kind==Call::Altitude) {
        if (m.value>=1000) {
            digit(m.value/1000);
            append(p.thousand);
        }
        if (m.value%1000) append(p.half);
        snprintf(caption_,sizeof(caption_),"%d feet",m.value);
    } else {
        snprintf(caption_,sizeof(caption_),"%s",m.caption);
    }
    if (!request) append(m.who);
}

int Radio::sample() {
    constexpr int ms=cue::sampleRate/1000;
    const uint32_t t=position_++;
    if (part_==Part::Word) {
        const Wave& w=waves[int(words_[index_])];
        // Linear interpolation to the existing 48 kHz stereo output.
        int pcm=0;
        if (w.frames) {
            const uint32_t ratio=cue::sampleRate/w.rate;
            const uint32_t i=t/ratio;
            const int a=w.sample(i), b=w.sample(i+1);
            pcm=a+(b-a)*int(t%ratio)/int(ratio);
            if (position_<w.frames*ratio) return pcm;
        }
        part_=++index_==count_ ? Part::Close : Part::Gap;
        position_=0;
        return pcm;
    }
    if (part_==Part::Gap) {
        if (position_>=ms*22) {
            part_=Part::Word;
            position_=0;
        }
        return 0;
    }
    if (part_==Part::Tail) {
        if (position_>=ms*150) finish();
        return 0;
    }
    // Model the brief hiss of the receiver opening and closing. Filter
    // fresh noise at the output rate to avoid sharp sample-and-hold edges.
    const bool opening=part_==Part::Open;
    const uint32_t duration=ms*(opening?55:95);
    if (!t) rumble_=band_=hiss_=0;
    random_=1664525u*random_+1013904223u;
    const float noise=int(random_>>16)-32768;
    // Remove the low end, then roll off treble in two stages.
    rumble_+=(noise-rumble_)*0.09f;
    band_+=(noise-rumble_-band_)*0.34f;
    hiss_+=(band_-hiss_)*0.28f;

    // Both endpoints and their slopes meet silence. Let the squelch
    // linger a little longer on release without delaying the next call.
    const uint32_t attack=ms*(opening?12:16);
    const float u=t<attack ? float(t)/attack : float(duration-1-t)/(duration-1-attack);
    const float envelope=u*u*(3-2*u);
    if (position_>=duration) {
        part_=opening ? Part::Word : Part::Tail;
        position_=0;
    }
    return int(hiss_*envelope*(opening?0.18f:0.23f));
}

void Radio::render(cue::Block& out) {
    for (auto& frame:out) {
        const int pcm=active()?sample():0;
        const auto value=int16_t(muted?0:pcm*volume/7);
        frame={value,value};
    }
}
} // namespace radio
