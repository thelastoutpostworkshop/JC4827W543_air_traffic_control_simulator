#include "../src/graphics/Screen.h"
#include "../src/graphics/Transfer.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace atc;

namespace {
using Pixels=std::vector<Color>;
constexpr int count=Width*Height;

void canvasParity(CanvasModes modes) {
    // A guard pixel on each side also tests a misaligned start.
    Pixels base(count+2),fast;
    for (unsigned i=0;i<base.size();++i) base[i]=Color(i*40507u);
    fast=base;
    Damage a,b;
    Canvas original(base.data()+1,&a),candidate(fast.data()+1,&b,modes);
    auto check=[&](auto draw) {
        a=b=Damage{};
        draw(original);
        draw(candidate);
        assert(base==fast && !std::memcmp(a.bits,b.bits,sizeof(a.bits)));
    };
    for (int left:{-7,0,1,15,16,479}) {
        check([&](Canvas& g) {
            for (int w=0;w<=35;++w) g.rect({left,7*w,w,5},Color(0x8421u*w));
            g.rect({left,Height-1,Width,3},0xc55a);
        });
        for (int alpha:{-1,0,1,3,4,5,127,128,251,252,254,255,256}) {
            check([&](Canvas& g){g.pixel(left,16,0x351f,alpha);});
        }
    }
    for (auto font:{Font::Small,Font::Body,Font::Bold,Font::Title}) {
        for (int ch=32;ch<=126;++ch) {
            const char s[]={char(ch),0};
            check([&](Canvas& g) {
                g.clip(13,78);
                g.text(-4,19,s,font,0xfba1);
                g.text(15,34,s,font,0x00df);
                g.text(31,51,s,font,0x1050);
                g.text(475,80,s,font,0x78ea);
            });
        }
    }
    for (int scale:{1,2,3,5}) check([&](Canvas& g) {
        g.clip(5,Height-3);
        const char* s="A 0 7 W 23";
        const int end=g.largeText(-5,46,s,scale,0xf795,2);
        assert(end==-5+scale*Canvas::measure(s,Font::Title)+int(std::strlen(s))*2);
        g.largeText(438,Height,"SCORE",scale,0x421f);
    });
}

void transferPacking() {
    Pixels frame(count),strip(Width*Damage::tile+2);
    for (unsigned i=0;i<frame.size();++i) frame[i]=Color(i*63247u);
    frame[0]=0xf800; frame[1]=0x07e0; frame[2]=0x001f; frame[3]=0x1234;
    const auto untouched=frame;
    for (Box b:{Box{0,0,Width,16},Box{48,17,176,16},Box{15,91,3,5},Box{479,271,1,1},Box{464,256,16,16}}) {
        for (int offset:{0,1}) {
            std::fill(strip.begin(),strip.end(),0x5a5a);
            assert(packTransfer(strip.data()+offset,frame.data(),b));
            const auto* wire=reinterpret_cast<const uint8_t*>(strip.data()+offset);
            for (int j=0;j<b.h;++j) for (int i=0;i<b.w;++i) {
                const Color c=frame[(b.y+j)*Width+b.x+i];
                assert(*wire++==uint8_t(c>>8));
                assert(*wire++==uint8_t(c));
            }
            assert(!offset || strip.front()==0x5a5a);
            assert(strip[offset+b.w*b.h]==0x5a5a);
        }
    }
    assert(frame==untouched);
    for (Box b:{Box{0,0,1,17},Box{-1,0,16,1},Box{0,271,16,2},Box{479,1,2,2},Box{16,16,0,1}})
        assert(!packTransfer(strip.data(),frame.data(),b));
    assert(!packTransfer(nullptr,frame.data(),{0,0,16,16}));
}

#if ATC_DEVELOPER_MODE
void comparisons() {
    Benchmarks suite{true};
    Pixels map(count,0x46ab),frame(count),scratch(count);
    using Status=Benchmarks::Status;
    for (const auto& row:suite.rows)
        assert(row.fast && row.status==Status::Idle && !row.baseUs && !row.fastUs);
    static uint32_t clock;
    auto now=[](){return clock+=17;};
    for (auto test:{Benchmarks::Graphics,Benchmarks::Text}) {
        auto& row=suite.rows[test];
        suite.compare(test,true,map.data(),frame.data(),scratch.data(),now);
        assert(row.fast && row.status==Status::Matched && row.baseUs==17 && row.fastUs==17);
        assert(frame==scratch && frame!=map);
    }
    assert(suite.modes().graphics && suite.modes().text);
    suite.compare(Benchmarks::Graphics,false,map.data(),frame.data(),scratch.data(),now);
    assert(!suite.modes().graphics && suite.modes().text);
    suite.compare(Benchmarks::Text,true,map.data(),frame.data(),nullptr,now);
    assert(suite.rows[Benchmarks::Text].status==Status::NoMemory && !suite.modes().text);
    assert(!suite.modes().graphics && suite.rows[Benchmarks::WeatherScan].fast && suite.rows[Benchmarks::Display].fast);

    // Record sends with deliberately different costs to check timing attribution.
    static int checks,sends;
    checks=sends=0;
    auto verify=[](const Color*,int x,int y,int w,int h) {
        ++checks;
        return validTransfer({x,y,w,h});
    };
    auto send=[](const Color*,int,int,int,int,bool fast) {
        assert(checks==5);
        assert(fast==((sends/10)%2==(sends/5)%2));
        ++sends;
        clock+=fast?7:11;
    };
    const auto& display=suite.rows[Benchmarks::Display];
    suite.compareDisplay(true,frame.data(),now,verify,send);
    assert(sends==10*(Benchmarks::Runs+1) && display.fast && display.status==Status::Matched);
    assert(display.baseUs==17+5*11 && display.fastUs==17+5*7);
    suite.compareDisplay(true,frame.data(),now,[](const Color*,int,int,int,int){return false;},send);
    assert(!display.fast && display.status==Status::Mismatch && sends==10*(Benchmarks::Runs+1));

    const auto& restore=suite.rows[Benchmarks::Restore];
    for (bool hybrid:{false,true}) {
        suite.rows[Benchmarks::WeatherScan].fast=hybrid;
        suite.compare(Benchmarks::Restore,hybrid,map.data(),frame.data(),scratch.data(),now);
        assert(restore.fast==hybrid && restore.status==Status::Matched);
        assert(restore.baseUs==17 && restore.fastUs==17);
    }
    assert(suite.tiles.mode==TileMode::Asm);
    TileHistory history{scratch.data()};
    auto transmit=[](const Color*,int,int,int w,int h,bool packed) {
        assert(h==Damage::tile && !packed);
        clock+=w/Damage::tile;
    };
    for (auto mode:{TileMode::All,TileMode::Cpp,TileMode::Asm}) {
        suite.compareTiles(mode,frame.data(),history,now,transmit);
        const auto& t=suite.tiles;
        assert(t.mode==mode && !history.valid && t.status==Status::Matched);
        assert(t.total==54 && t.sent==11);
        assert(t.us[0]==17+54 && t.us[1]==17+11 && t.us[2]==17+11);
    }
    history.pixels=nullptr;
    suite.compareTiles(TileMode::Asm,frame.data(),history,now,transmit);
    assert(suite.tiles.mode==TileMode::All && suite.tiles.status==Status::NoMemory);
}
#endif
} // namespace

void testCanvas() {
    for (CanvasModes m:{CanvasModes{true,false},CanvasModes{false,true},CanvasModes{true,true}})
        canvasParity(m);
    transferPacking();
#if ATC_DEVELOPER_MODE
    comparisons();
    fprintf(stderr,"Passed developer benchmark controls.\n");
#endif
    fprintf(stderr,"Passed RGB565, text, tile damage and transfer byte order.\n");
}
