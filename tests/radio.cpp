#include "../src/audio/Radio.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>

namespace {
using namespace radio;

// Tag the expected fragments with increasing levels. A complete flat block
// identifies a fragment in the rendered audio, independently of its caption.
void checkWords(const char* code,Call kind,int value,const Clip (&expected)[5]) {
    uint8_t tags[5][240]; // 30 ms each
    std::fill_n(waves,ClipCount,Wave{});
    for (int i=0;i<5;++i) {
        std::fill_n(tags[i],240,uint8_t(140+15*i));
        waves[int(expected[i])]={tags[i],240,8000,8};
    }
    Radio r;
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
    assert(words==5 && !r.active());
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
} // namespace

void testRadio() {
    using namespace radio;
    const int valid=loadEmbedded();
    assert(valid==ClipCount);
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
