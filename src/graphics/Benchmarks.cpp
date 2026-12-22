#include "Benchmarks.h"
#if ATC_DEVELOPER_MODE
#include "Weather.h"
#include <cstring>
#include <iterator>

namespace atc {
namespace {
constexpr Box runs[]={{0,0,16,16},{16,48,96,16},{160,96,240,16},{0,144,Width,16},{448,256,32,16}};

// Three fixed workloads per renderer. Include clipping, odd widths, partially
// covered edges and gaps between dirty tiles as in the real radar.
void graphics(Canvas& g,int phase) {
    constexpr Point plane[]={{213,74},{229,104},{218,100},{213,115},{208,100},{197,104}};
    g.clip(MapTop,MapBottom);
    g.rect({-5,27,Width+10,12},rgb(0x112e42));
    g.rect({479,MapTop,3,Height},rgb(0x79e2fb));
    for (int i=0;i<9;++i) {
        const int x=(i*137+phase*11)%Width-17,y=44+i*19;
        g.roundRect({x,y,91,29},6,rgb(0x122c40));
        g.line(x+2,y+8,x+122,y-13,rgb(0x57d1fb),1.6f);
        g.dot(x+105,y+0.25f,4.3f,rgb(0xffbb56));
        g.pixel(x+4,y+4,rgb(0xff4444),1+30*i);
    }
    g.circle(213,95,29+phase,rgb(0x66e1ef),1.5f);
    g.polygon(plane,6,rgb(0xe5f6ff));
}

void lettering(Canvas& g,int phase) {
    constexpr const char* calls[]={"ACA452","WJA217","AFR831"};
    g.clip(MapTop,MapBottom);
    for (int i=0;i<9;++i) {
        const int x=(i*133+phase*7)%Width-5,y=37+21*i;
        g.text(x,y,calls[(i+phase)%3],Font::Bold,rgb(0xf6feff));
        g.text(x,y+13,"2400   150 kt",Font::Small,rgb(0xa9dbed));
    }
    g.text(8,185,"Turn left heading 090",Font::Body,rgb(0x70ddf6));
    g.text(371,112,"Runway 12",Font::Title,rgb(0xffbc57));
    g.largeText(373,224,"700",2,rgb(0xf2ffff),1);
}

// One discarded warm-up. Each measured pair runs again three iterations
// later with order reversed and the other destination buffer.
template<class Run>
void measure(Benchmarks::Result& result,bool fast,Run run) {
    uint32_t baseUs=0,fastUs=0;
    for (int i=0;i<=Benchmarks::Runs;++i) {
        uint32_t base,optimized;
        if (!run(i,i%2==0,base,optimized)) {
            result={false,Benchmarks::Status::Mismatch};
            return;
        }
        if (i) {
            baseUs+=base;
            fastUs+=optimized;
        }
    }
    result={fast,Benchmarks::Status::Matched,baseUs/Benchmarks::Runs,fastUs/Benchmarks::Runs};
}
} // namespace

void Benchmarks::compare(Test test,bool fast,const Color* map,Color* frame,Color* scratch,Clock now) {
    if (test==Display || test>=Count) return;
    if (!scratch) {
        rows[test]={false,Status::NoMemory};
        return;
    }
    constexpr size_t bytes=Width*Height*sizeof(Color);
    constexpr uint32_t times[]={0,30000,60000};
    static_assert(Runs==2*std::size(times));
    Weather scene;
    Damage unused;
    measure(rows[test],fast,[&](int i,bool fastFirst,uint32_t& base,uint32_t& optimized) {
        const int phase=i%std::size(times);
        if (test==WeatherScan || test==Restore) scene.update(times[phase],true,unused);
        Damage a,b;
        auto render=[&](bool useFast,Color* dst,Damage& dirty) {
            // Restoration must supply its own background. Different sentinel
            // pixels expose missing writes in clear parts of the weather grid.
            if (test==Restore) std::memset(dst,useFast?0x55:0xaa,bytes);
            else std::memcpy(dst,map,bytes);
            Canvas canvas(dst,&dirty,{useFast && test==Graphics,useFast && test==Text});
            const uint32_t start=now();
            if (test==WeatherScan)
                scene.compose(dst,{0,MapTop,Width,MapBottom-MapTop},useFast?WxRenderer::Hybrid:WxRenderer::Cpp);
            else if (test==Restore) {
                const auto renderer=rows[WeatherScan].fast?WxRenderer::Hybrid:WxRenderer::Cpp;
                for (int y=0;y<MapBottom;y+=Damage::tile)
                    scene.restore(dst,map,{0,y,Width,Damage::tile},renderer,useFast);
            } else if (test==Graphics) graphics(canvas,phase);
            else lettering(canvas,phase);
            return now()-start;
        };
        const auto first=render(fastFirst,scratch,a);
        const auto second=render(!fastFirst,frame,b);
        base=fastFirst?second:first;
        optimized=fastFirst?first:second;
        if (test==Restore)
            return std::memcmp(frame+Width*MapTop,scratch+Width*MapTop,Width*(MapBottom-MapTop)*sizeof(Color))==0;
        return std::memcmp(frame,scratch,bytes)==0 && std::memcmp(a.bits,b.bits,sizeof(a.bits))==0;
    });
}

void Benchmarks::compareDisplay(bool fast,const Color* frame,Clock now,Check check,Send send) {
    // Real, synchronous QSPI transfers, from a single tile to a multi-chunk
    // full band. The panel has no readback, so check packing separately.
    for (Box b:runs) {
        if (!check(frame,b.x,b.y,b.w,b.h)) {
            rows[Display]={false,Status::Mismatch};
            return;
        }
    }
    auto transfer=[&](bool useFast) {
        const uint32_t start=now();
        for (Box b:runs) send(frame,b.x,b.y,b.w,b.h,useFast);
        return now()-start;
    };
    measure(rows[Display],fast,[&](int,bool fastFirst,uint32_t& base,uint32_t& optimized) {
        const auto first=transfer(fastFirst);
        const auto second=transfer(!fastFirst);
        base=fastFirst?second:first;
        optimized=fastFirst?first:second;
        return true;
    });
}

void Benchmarks::compareTiles(TileMode requested,const Color* frame,TileHistory& history,Clock now,Send send) {
    // The panel stays on the diagnostics image. Vary only the saved image,
    // creating known differences at the first and last pixel of a tile.
    history.invalidate();
    tiles={};
    if (!history.pixels) {
        tiles.status=Status::NoMemory;
        return;
    }
    Damage candidate,expected;
    int index=0;
    for (Box b:runs) {
        candidate.mark(b.x,b.y,b.x+b.w,b.y+b.h);
        for (int x=b.x;x<b.x+b.w;x+=Damage::tile)
            if (index++%5==0) expected.point(x,b.y);
    }
    constexpr TileMode modes[]={TileMode::All,TileMode::Cpp,TileMode::Asm};
    static_assert(Runs%3==0);
    uint32_t elapsed[3]{};
    for (int i=0;i<=Runs;++i) for (int j=0;j<3;++j) {
        const int k=(i+j)%3; // Rotate who runs first, discard the first triplet.
        for (Box b:runs) history.remember(frame,b);
        expected.visit([&](Box b) {
            const int edge=(i&1)?Damage::tile-1:0;
            history.pixels[(b.y+edge)*Width+b.x+edge]^=1;
        });
        history.valid=true;
        const uint32_t start=now();
        const Damage sent=history.present(frame,candidate,modes[k],rows[Display].fast,send);
        const uint32_t cost=now()-start;
        history.invalidate();
        const Damage& wanted=k?expected:candidate;
        if (std::memcmp(sent.bits,wanted.bits,sizeof(sent.bits))) {
            tiles.status=Status::Mismatch;
            return;
        }
        if (i) elapsed[k]+=cost;
    }
    tiles.mode=requested;
    tiles.status=Status::Matched;
    tiles.total=candidate.count();
    tiles.sent=expected.count();
    for (int k=0;k<3;++k) tiles.us[k]=elapsed[k]/Runs;
}
} // namespace atc
#endif
