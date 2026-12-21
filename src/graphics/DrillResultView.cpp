#include "DrillResultView.h"
#include <cstdio>

namespace atc {
namespace {
constexpr Color navy=rgb(0x071827), slate=rgb(0x103149), edge=rgb(0x31536d);
constexpr Color white=rgb(0xf1f8ff), soft=rgb(0xbad2e4), cyan=rgb(0x40dcff);
constexpr Color green=rgb(0x60e5b1), amber=rgb(0xffc070);

void verdict(Canvas& g,bool pass) {
    const Color ink=pass?green:amber;
    g.circle(423,84,24,ink,2);
    if (pass) {
        g.line(411,84,420,93,ink,4);
        g.line(420,93,436,75,ink,4);
    } else {
        g.line(423,72,423,86,ink,4);
        g.dot(423,95,2.5f,ink);
    }
}
} // namespace

void drawDrillResult(Canvas& g,const DrillResult& result) {
    char detail[64],time[32];
    const char* tip;
    const char* reason;
    const char* summary;
    switch (result.outcome) {
        case DrillOutcome::Separated:
            summary="All aircraft stayed safely apart for 40 seconds.";
            tip="A turn or a climb can prevent a close pass.";
            reason="Allow five seconds to climb 1,000 ft.";
            break;
        case DrillOutcome::SeparationLost:
            snprintf(detail,sizeof(detail),"%s and %s came too close.",result.first,result.second);
            summary=detail;
            tip="Turn one aircraft away as soon as the warning appears.";
            reason="Or keep the aircraft at least 1,000 ft apart vertically.";
            break;
        case DrillOutcome::Sequenced:
            summary="POE348 departed between the two arrivals.";
            tip="Each flight needs the runway for 16 seconds.";
            reason="Leaving a gap kept UAL385 on time despite low fuel.";
            break;
        case DrillOutcome::Recovered:
            summary="You held JBU624 so UAL385 could land first.";
            tip="The 11-second gap was too short for a 16-second rollout.";
            reason="Next time, wait until 1:20 to launch POE348.";
            break;
        case DrillOutcome::AutoHold:
            summary="The simulator extended JBU624's hold for you.";
            tip="Tap Hold JBU624 before the first circuit ends.";
            reason="Two extra circuits let low-fuel UAL385 land first.";
            break;
        case DrillOutcome::DepartureMissed:
            summary="POE348 missed the gap between the arrivals.";
            tip="Tap Wait for POE348 at the start.";
            reason="Tap Take off between 1:20 and 1:22.";
            break;
        default: return;
    }
    const bool passed=result.success();
    const Color ink=passed?green:amber;
    const uint32_t seconds=result.elapsedMs/1000+(result.crossing?0:50);
    snprintf(time,sizeof(time),"%s   %u:%02u",result.crossing?"Elapsed":"Runway clock",
             unsigned(seconds/60),unsigned(seconds%60));
    g.rect({0,0,Width,Height},navy);
    g.text(16,27,result.crossing?"Crossing drill":"Runway drill",Font::Title,white);
    g.text(464-g.measure(time,Font::Bold),26,time,Font::Bold,soft);
    g.roundRect({14,40,452,97},10,slate);
    g.text(28,59,passed?"PASSED":"FAILED",Font::Bold,ink);
    g.largeText(27,99,result.title(),2,white,-1);
    g.text(28,124,summary,Font::Body,soft);
    verdict(g,passed);
    g.text(16,157,"CONTROLLER TIP",Font::Small,cyan);
    g.rect({130,152,334,1},edge);
    g.text(16,177,tip,Font::Body,white);
    g.text(16,197,reason,Font::Body,soft);
    auto button=[&](Box b,const char* label,Color fill,Color text) {
        g.roundRect(b,9,fill);
        g.text(b.x+(b.w-g.measure(label,Font::Title))/2,242,label,Font::Title,text);
    };
    button(DrillPractice,"Practice",slate,white);
    button(DrillRetry,"Retry",cyan,navy);
}
} // namespace atc
