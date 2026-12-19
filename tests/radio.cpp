#include "../src/audio/Radio.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
using namespace radio;

// Tag the expected fragments with increasing levels. A complete flat block
// identifies a fragment in the rendered audio, independently of its caption.
template<size_t Count>
void checkWords(const char* code,Call kind,int value,const Clip (&expected)[Count],bool lake=false) {
    uint8_t tags[Count][240]; // 30 ms each
    std::fill_n(waves,ClipCount,Wave{});
    for (size_t i=0;i<Count;++i) {
        std::fill_n(tags[i],240,uint8_t(140+15*i));
        waves[int(expected[i])]={tags[i],240,8000,8};
    }
    Radio r;
    r.lake=lake;
    r.say(code,kind,value);
    int previous=0,words=0;
    for (int i=0;r.active() && i<200;++i) {
        cue::Block block;
        r.render(block);
        const int level=block[0].left;
        if (level==0 || level==previous) continue;
        bool flat=true;
        for (auto frame:block) if (frame.left!=level) flat=false;
        if (!flat) continue;
        assert(level>previous);
        previous=level;
        ++words;
    }
    assert(words==int(Count) && !r.active());
    loadEmbedded(); // Restore flash-backed samples before the tags expire.
}

int finish(Radio& r) {
    assert(r.active());
    const auto revision=r.revision;
    int peak=0;
    for (int i=0;r.revision==revision && i<1000;++i) {
        cue::Block block;
        r.render(block);
        for (auto frame:block) {
            assert(frame.left==frame.right);
            peak=std::max(peak,std::abs(int(frame.left)));
        }
    }
    assert(r.revision!=revision && peak<32767);
    assert(r.muted ? peak==0 : peak>0);
    return peak;
}

void testLakeHaven() {
    checkWords("ACA452",Call::Inbound,0,{Clip::ACA452,Clip::LakeInbound},true);
    checkWords("WJA217",Call::Ready,0,{Clip::WJA217,Clip::LakeReady},true);
    checkWords("UAL385",Call::Land,0,{Clip::LakeLand,Clip::UAL385},true);
    checkWords("AAL785",Call::Wait,0,{Clip::LakeWait,Clip::AAL785},true);
    checkWords("POE348",Call::Takeoff,0,{Clip::LakeTakeoff,Clip::POE348},true);
    checkWords("ACA452",Call::Inbound,0,{Clip::ACA452,Clip::Inbound});
    checkWords("WJA217",Call::Ready,0,{Clip::WJA217,Clip::Ready});
    checkWords("UAL385",Call::Land,0,{Clip::Land,Clip::UAL385});
    checkWords("AAL785",Call::Wait,0,{Clip::Wait,Clip::AAL785});
    checkWords("POE348",Call::Takeoff,0,{Clip::Takeoff,Clip::POE348});

    Radio r;
    r.lake=true;
    r.muted=true;
    r.say("WJA217",Call::Ready);
    r.say("ACA452",Call::Inbound);
    r.alert(Alert::Runway);
    finish(r);
    assert(!std::strcmp(r.caption(),"Ready on 12"));
    finish(r);
    assert(!std::strcmp(r.caption(),"Request RWY 12"));
    finish(r);
    r.say("WJA217",Call::Wait);
    r.say("ACA452",Call::Land);
    assert(!std::strcmp(r.caption(),"Hold short 12"));
    finish(r);
    assert(!std::strcmp(r.caption(),"Cleared on 12"));
    finish(r);
    r.say("WJA217",Call::Takeoff);
    finish(r);
    r.replay();
    assert(!std::strcmp(r.caption(),"Takeoff 12"));
    // Returning to practice must clear the Lake Haven queue and airport.
    r.clear();
    assert(!r.lake && r.muted);
    r.say("WJA217",Call::Ready);
    assert(!std::strcmp(r.caption(),"Ready on 07"));
}

void testSquelch() {
    constexpr int ms=cue::sampleRate/1000;
    const auto frames=[](Clip clip) {
        const auto& w=waves[int(clip)];
        return int(w.frames)*(cue::sampleRate/w.rate);
    };
    const int close=55*ms+frames(Clip::ACA452)+22*ms+frames(Clip::Inbound);
    Radio r;
    for (int volume=1;volume<=5;++volume) {
        r.volume=volume;
        r.say("ACA452",Call::Inbound);
        std::vector<int> pcm;
        while (r.active()) {
            cue::Block block;
            r.render(block);
            for (const auto& frame:block) pcm.push_back(frame.left);
        }
        assert(int(pcm.size())>=close+95*ms);
        auto check=[&](int start,int length) {
            assert(!pcm[start] && !pcm[start+length-1]);
            int peak=0;
            for (int i=1;i<length;++i) {
                const int value=pcm[start+i];
                // Both edges ease through silence, even at maximum volume.
                if (i<ms || i>=length-ms) assert(std::abs(value)<50);
                assert(std::abs(value-pcm[start+i-1])<1600);
                peak=std::max(peak,std::abs(value));
            }
            assert(peak>100 && peak<3600);
        };
        check(0,55*ms);
        check(close,95*ms);
    }
}

void testMayday() {
    Radio r;
    r.say("AFR831",Call::Contact);
    r.say("AFR831",Call::Heading,90);
    r.say("AFR831",Call::Mayday);
    assert(!r.pending() && !std::strcmp(r.caption(),"MAYDAY"));
    assert(!std::strcmp(r.callsign(),"AFR831"));
    finish(r);
    r.muted=true;
    r.replay();
    assert(!std::strcmp(r.caption(),"MAYDAY"));
    finish(r);
    assert(!r.active());

    // The distress call interrupts another pilot. A tower alert can still
    // take over, but the Mayday and priority readback must resume first.
    r.muted=false;
    r.say("WJA217",Call::Ready);
    r.say("AFR831",Call::Mayday);
    assert(r.pending()==1 && !std::strcmp(r.caption(),"MAYDAY"));
    r.alert(Alert::Traffic);
    r.say("AFR831",Call::PriorityLand);
    r.say("ACA452",Call::LowFuel);
    assert(r.pending()==4 && !std::strcmp(r.callsign(),"TOWER"));
    finish(r);
    assert(!std::strcmp(r.caption(),"MAYDAY"));
    finish(r);
    assert(!std::strcmp(r.callsign(),"AFR831") && !std::strcmp(r.caption(),"Cleared to land"));
    finish(r);
    assert(!std::strcmp(r.caption(),"LOW FUEL"));
    finish(r);
    assert(!std::strcmp(r.callsign(),"WJA217"));
    finish(r);
    assert(!r.active());

    // Flood the queue during a warning, then cancel the warning.
    r.alert(Alert::Runway);
    r.say("AFR831",Call::Mayday);
    r.say("AFR831",Call::PriorityLand);
    for (int i=0;i<int(Clip::AFR831);++i) r.say(assets[i].name,Call::Heading,120);
    assert(!std::strcmp(r.caption(),"RWY CONFLICT"));
    r.alert(Alert::None);
    assert(!std::strcmp(r.caption(),"MAYDAY"));
    finish(r);
    assert(!std::strcmp(r.caption(),"Cleared to land"));
}

void testAlerts() {
    Radio r;
    r.say("AFR831",Call::Heading,35);
    cue::Block block;
    for (int i=0;i<20;++i) r.render(block);
    r.say("ACA452",Call::LowFuel);
    r.alert(Alert::Traffic);
    assert(!std::strcmp(r.callsign(),"TOWER") && !std::strcmp(r.caption(),"TRAFFIC"));
    const auto revision=r.revision;
    r.alert(Alert::Traffic);
    r.replay();
    assert(r.revision==revision && r.pending()==2);
    finish(r);
    assert(!std::strcmp(r.caption(),"LOW FUEL"));
    finish(r);
    assert(!std::strcmp(r.callsign(),"AFR831") && std::strstr(r.caption(),"035"));
    finish(r);
    r.alert(Alert::Traffic);
    assert(!r.active());

    // Replay can only repeat a pilot. Replacing and cancelling warnings
    // must leave just the latest setting in the interrupted readback.
    r.alert(Alert::None);
    r.replay();
    assert(r.active() && std::strstr(r.caption(),"035"));
    r.alert(Alert::Runway);
    assert(!std::strcmp(r.caption(),"RWY CONFLICT"));
    r.say("AFR831",Call::Heading,260);
    r.alert(Alert::Traffic);
    assert(r.pending()==1 && !std::strcmp(r.caption(),"TRAFFIC"));
    r.alert(Alert::None);
    assert(!r.pending() && std::strstr(r.caption(),"260"));
    finish(r);
    assert(!r.active());
    r.say("WJA217",Call::Ready);
    r.say("WJA217",Call::Takeoff);
    r.alert(Alert::Runway);
    finish(r);
    assert(!r.pending() && !std::strcmp(r.caption(),"Takeoff 07"));

    r.clear();
    r.muted=true;
    r.alert(Alert::Runway);
    assert(!std::strcmp(r.caption(),"RWY CONFLICT"));
    finish(r);
    r.alert(Alert::Runway);
    assert(!r.active());
    r.alert(Alert::None);
    r.replay();
    assert(!r.active());
    r.alert(Alert::Runway);
    assert(r.active());
    r.clear();
    assert(!r.active() && !*r.caption());
    r.alert(Alert::Runway);
    assert(r.active());
    r.alert(Alert::None);
    assert(!r.active() && !*r.caption());
}
} // namespace

void testRadio() {
    using namespace radio;
    const int valid=loadEmbedded();
    assert(valid==ClipCount);
    testLakeHaven();
    testSquelch();
    testAlerts();
    testMayday();
    checkWords("AFR831",Call::Mayday,0,{Clip::Mayday,Clip::AFR831,Clip::PriorityRequest});
    checkWords("AFR831",Call::PriorityLand,0,{Clip::PriorityLand,Clip::AFR831});
    checkWords("ACA452",Call::Altitude,2500,
               {Clip::V0Altitude,Clip::V0D2,Clip::V0Thousand,Clip::V0Half,Clip::ACA452});
    checkWords("WJA217",Call::Speed,190,
               {Clip::V1Speed,Clip::V1D1,Clip::V1D9,Clip::V1D0,Clip::WJA217});
    checkWords("AFR831",Call::Heading,35,
               {Clip::V2Heading,Clip::V2D0,Clip::V2D3,Clip::V2D5,Clip::AFR831});

    Radio r;
    r.say("WJA217",Call::Ready);
    char selected[]="AFR831";
    r.say(selected,Call::Heading,125);
    r.say(selected,Call::Heading,35);
    std::strcpy(selected,"ACA452");
    r.say(selected,Call::LowFuel);
    assert(r.pending()==2 && !std::strcmp(r.callsign(),"WJA217"));
    finish(r);
    assert(!std::strcmp(r.callsign(),"ACA452") && !std::strcmp(r.caption(),"LOW FUEL"));
    finish(r);
    assert(!std::strcmp(r.callsign(),"AFR831") && std::strstr(r.caption(),"035"));
    r.volume=1;
    const int quiet=finish(r);
    assert(!r.active() && !r.pending());
    r.volume=5;
    r.replay();
    assert(!std::strcmp(r.callsign(),"AFR831") && std::strstr(r.caption(),"035"));
    const int loud=finish(r);
    assert(loud>quiet);
    r.muted=true;
    r.replay();
    finish(r);
    assert(!r.active() && r.volume==5);
}
