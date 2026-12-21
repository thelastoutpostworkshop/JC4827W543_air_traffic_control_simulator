#include "ShiftReport.h"
#include "Menu.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace atc {
namespace {
constexpr Color navy=rgb(0x071827), slate=rgb(0x103149), edge=rgb(0x31536d);
constexpr Color white=rgb(0xf1f8ff), soft=rgb(0xbad2e4), cyan=rgb(0x40dcff);
constexpr Color green=rgb(0x60e5b1), amber=rgb(0xffc070);

void masthead(Canvas& g,int id,bool random) {
    // Tower, with a beacon and a glazed cab.
    g.line(25,6,25,12,cyan,1.5f);
    g.dot(25,6,1.6f,cyan);
    constexpr Point cab[]={{14,12},{36,12},{32,21},{18,21}};
    g.polygon(cab,4,cyan);
    g.line(21,14,22,19,navy,1.6f);
    g.line(29,14,28,19,navy,1.6f);
    g.rect({21,23,9,8},cyan);
    g.text(46,24,random?"Random shift":"Shift complete",Font::Title,white);
    char title[32];
    snprintf(title,sizeof(title),"%s   /   %s",airportName(id),shiftName(id));
    g.text(461-g.measure(title,Font::Bold),24,title,Font::Bold,soft);
}

void scoreScale(Canvas& g,int score) {
    const Color tint=score==700?green:cyan;
    const int px=39+score*133/700;
    for (int i=0;i<7;++i) {
        const int start=39+i*19;
        g.roundRect({start,116,16,3},1,edge);
        g.roundRect({start,116,std::clamp(px-start,0,16),3},1,tint);
    }
    // A jet tracks points earned along a seven-segment runway.
    const float x=float(px);
    const Point jet[]={{x+10,117},{x+7,116},{x+2,116},{x-3,109},{x-5,109},
        {x-3,116},{x-6,116},{x-8,114},{x-9,114},{x-8,117},{x-9,120},
        {x-8,120},{x-6,118},{x-3,118},{x-5,125},{x-3,125},{x+2,118},{x+7,118}};
    g.dot(x,117,10,slate);
    g.polygon(jet,18,tint);
    for (int i=0;i<18;++i) {
        const auto a=jet[i],b=jet[(i+1)%18];
        g.line(a.x,a.y,b.x,b.y,tint);
    }
}

void scorecard(Canvas& g,const ShiftReport& r) {
    g.roundRect({14,40,452,96},10,slate);
    char label[32];
    if (!r.storageOK) snprintf(label,sizeof(label),"NOT SAVED");
    else if (r.personalBest && r.score>0) snprintf(label,sizeof(label),"NEW BEST");
    else snprintf(label,sizeof(label),"BEST   %d",r.best);
    g.text(29,59,label,Font::Small,r.storageOK?cyan:amber);
    if (!r.random) stars(g,123,55,Career::stars(r.score));
    char digits[12];
    snprintf(digits,sizeof(digits),"%d",r.score);
    const int end=g.largeText(28,101,digits,3,white);
    g.text(end+6,100,"/ 700",Font::Title,soft);
    scoreScale(g,r.score);
    g.rect({195,51,1,74},edge);

    auto row=[&](int y,const char* label,const char* format,int value,int delta) {
        g.text(212,y,label,Font::Bold,white);
        char amount[20];
        snprintf(amount,sizeof(amount),format,value);
        g.text(369-g.measure(amount,Font::Bold),y,amount,Font::Bold,soft);
        snprintf(amount,sizeof(amount),delta?"%+d":"%d",delta);
        g.text(449-g.measure(amount,Font::Title),y,amount,Font::Title,
               delta>0?green:delta<0?amber:soft);
    };
    row(65,"Flights","%d / 7",r.completed,100*r.completed);
    row(93,"Delay","%d s",r.delaySeconds,-r.delaySeconds);
    row(121,"Conflicts","%d",r.conflicts,-50*r.conflicts);
}

void decision(Canvas& g,const ShiftReport& r) {
    const Color tint=r.conflicts?amber:r.score==700?green:cyan;
    g.text(16,155,"KEY DECISION",Font::Small,tint);
    g.rect({108,151,356,1},edge);
    constexpr int space=Width-32;
    const Font title=g.measure(r.headline,Font::Title)<=space?Font::Title:
                     g.measure(r.headline,Font::Bold)<=space?Font::Bold:Font::Small;
    g.text(16,175,r.headline,title,white);
    if (g.measure(r.advice,Font::Body)<=space) {
        g.text(16,195,r.advice,Font::Body,soft);
        return;
    }
    // Split longer instructions at a word boundary.
    char first[57];
    snprintf(first,sizeof(first),"%s",r.advice);
    int cut=int(strlen(first));
    while (cut>0 && g.measure(first,Font::Body)>space) first[--cut]=0;
    if (char* word=strrchr(first,' '); word && g.measure(r.advice+(word-first)+1,Font::Body)<=space) {
        *word=0;
        cut=int(word-first)+1;
    }
    g.text(16,191,first,Font::Body,soft);
    g.text(16,205,r.advice+cut,Font::Body,soft);
}

void buttons(Canvas& g) {
    auto button=[&](Box b,const char* label,Color fill,Color ink) {
        g.roundRect(b,9,fill);
        g.text(b.x+(b.w-g.measure(label,Font::Title))/2,244,label,Font::Title,ink);
    };
    button(ExitShift,"Home",slate,white);
    button(WatchShift,"Watch replay",slate,cyan);
    button(RetryShift,"Retry",cyan,navy);
}
} // namespace

void drawReport(Canvas& g,const ShiftReport& report) {
    g.rect({0,0,Width,Height},navy);
    masthead(g,report.scenario,report.random);
    scorecard(g,report);
    decision(g,report);
    buttons(g);
}
} // namespace atc
