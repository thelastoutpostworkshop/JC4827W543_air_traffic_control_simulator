#include "Weather.h"
#include "../simulation/Airfield.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>

#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif

namespace atc {
namespace {
constexpr int W=148,H=96;
constexpr int Columns=W/2+1,Rows=H/2+1;
constexpr uint32_t DriftMs=390;
constexpr int Span=660;
constexpr int Orange=7;
constexpr int FadeRight=98,FadeBottom=109;

int leftEdge(int id,uint32_t tick,int scenario) {
    constexpr int origin[]={389,127,576};
    constexpr int lake[]={226,395,461};
    constexpr int margin=(Span-Width)/2;
    const int start=scenario>=2?lake[id]:origin[id];
    return (start+Span+margin-int(tick%Span))%Span-margin-W/2;
}

// A small grid of smooth reflectivity samples for each moving storm.
// Multiple lobes, wind shear and fine noise produce uneven echo contours.
struct Lobe { float x,y,rx,ry,peak; };
constexpr Lobe storms[][5]={
    {{-13,5,32,27,176},{13,-6,30,26,142},{-39,1,21,18,92},
     {35,-15,26,16,83},{-23,22,26,14,86}},
    {{-28,7,25,24,81},{-4,0,36,24,116},{21,-14,23,20,94},
     {33,-8,21,17,67},{-33,20,21,13,61}},
    {{-21,-9,27,22,142},{6,2,28,25,171},{-38,-19,19,15,72},
     {21,16,23,18,104},{37,16,19,14,67}}
};

float jitter(int x,int y,int seed) {
    uint32_t n=uint32_t(x)*0x68e31da4u+uint32_t(y)*0x1b56c4e9u+uint32_t(seed)*0x9e3779b9u;
    n^=n>>13;
    n*=0x85ebca6bu;
    n^=n>>16;
    return float(n&255)/127.5f-1.f;
}

float noise(int x,int y,int scale,int seed) {
    const int i=x/scale,j=y/scale;
    const float u=float(x%scale)/scale,v=float(y%scale)/scale;
    const float a=jitter(i,j,seed)*(1-u)+jitter(i+1,j,seed)*u;
    const float b=jitter(i,j+1,seed)*(1-u)+jitter(i+1,j+1,seed)*u;
    return a+(b-a)*v;
}

struct Echoes {
    uint8_t data[3][Rows][Columns];
    // The flight predictor samples the weather every 25 ms. Cache the two
    // periodic motions so an exact forecast needs no per-sample trigonometry.
    int8_t sway[3][160],growth[3][120];
    Echoes() {
        for (int i=0;i<3;++i) {
            for (int j=0;j<160;++j)
                sway[i][j]=int8_t(roundf(7*sinf(j*0.03926991f+i)));
            for (int j=0;j<120;++j)
                growth[i][j]=int8_t(roundf(13*sinf(j*0.05235988f+i*2)));
        }
        for (int id=0;id<3;++id) for (int row=0;row<Rows;++row) {
            for (int col=0;col<Columns;++col) {
                const int x=col*2,y=row*2;
                const float u=x-W/2+7*noise(x,y,16,id+4);
                const float v=y-H/2+8*noise(x,y,14,id+8);
                float peak=0;
                for (const auto& l:storms[id]) {
                    const float dx=(u-l.x)/l.rx,dy=(v-l.y)/l.ry;
                    peak=std::max(peak,l.peak-122*(dx*dx+dy*dy));
                }
                const float variation=25*noise(x,y,10,id)+16*noise(x,y,5,id+12)+
                                      10*jitter(col,row,id+16);
                const int border=std::min({x,W-x,y,H-y});
                const float intensity=std::min(peak+variation,peak*2.f)*std::min(1.f,border/10.f);
                data[id][row][col]=uint8_t(std::clamp(intensity,0.f,255.f));
            }
        }
    }

    // Keep the per-pixel loop inline even in size-optimized firmware.
    [[gnu::always_inline]] int level(int id,int u,int v,int growth) const {
        const auto* a=data[id][v/2];
        const auto* d=data[id][v/2+(v&1)];
        const int p=u/2,q=p+(u&1);
        const int strength=(a[p]+a[q]+d[p]+d[q])/4+growth;
        return strength<18?-1:std::min(11,(strength-18)/15);
    }
};

const Echoes& samples() {
    static const Echoes echoes;
    return echoes;
}

struct Band { Color ink; int alpha; };
constexpr Band levels[]={
    {rgb(0x0c674e),14},{rgb(0x009954),17},{rgb(0x00c662),20},{rgb(0x4cde50),21},
    {rgb(0x9bec47),20},{rgb(0xffeb43),23},{rgb(0xffcb24),24},{rgb(0xff831e),25},
    {rgb(0xff4232),26},{rgb(0xf52348),27},{rgb(0xcb1646),28},{rgb(0xff5461),28}
};

// Keep the reference loop free of per-pixel calls under Arduino's -Os.
[[gnu::always_inline]] inline Color blend(Color base,Band band,int x,int y) {
    int a=band.alpha;
    // Fade behind the compass and scale without cutting a rectangular
    // hole out of a storm as it leaves the northwest corner.
    if (x<FadeRight && y<FadeBottom) {
        const int edge=std::clamp(std::max(x-72,y-84),0,24);
        a=a*(8+edge)/32;
    }
    const uint32_t rb=((band.ink&0xf81f)*a+(base&0xf81f)*(32-a)+0x8010)>>5;
    const uint32_t g=((band.ink&0x07e0)*a+(base&0x07e0)*(32-a)+0x200)>>5;
    return Color((rb&0xf81f)|(g&0x07e0));
}

// Leave five bits between channels for the alpha multiply. Move green to
// bits 21..26 so all three products and rounding biases fit in one word.
constexpr uint32_t Mask=0x07e0f81f;
constexpr uint32_t pack(Color c) { return (uint32_t(c)*0x10001u)&Mask; }
struct PackedBand { uint32_t inverse,ink; };
static_assert(sizeof(PackedBand)==8);
constexpr auto packed=[] {
    std::array<PackedBand,12> table{};
    for (unsigned i=0;i<table.size();++i) {
        const auto band=levels[i];
        table[i]={uint32_t(32-band.alpha),pack(band.ink)*band.alpha+0x02008010u};
    }
    return table;
}();

#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr bool HasAssembly=true;
extern "C" void atc_weather_pairs(Color* dst,const uint8_t* top,const uint8_t* bottom,
                                  int pairs,int bias,const PackedBand* bands);
#else
constexpr bool HasAssembly=false;
// Portable model for desktop parity tests. The device links WeatherPairs.S.
void atc_weather_pairs(Color* dst,const uint8_t* top,const uint8_t* bottom,
                       int pairs,int bias,const PackedBand* bands) {
    int left=top[0]+bottom[0];
    for (int i=0;i<pairs;++i) {
        const int right=top[i+1]+bottom[i+1];
        for (int k=0;k<2;++k,++dst) {
            const int n=(k?(left+right)/4:left/2)+bias;
            if (n<0) continue;
            const auto& band=bands[std::min(11,(n*137)>>11)];
            const uint32_t out=((pack(*dst)*band.inverse+band.ink)>>5)&Mask;
            *dst=Color(out|(out>>16));
        }
        left=right;
    }
}
#endif
} // namespace

bool Weather::hasAssembly() { return HasAssembly; }

uint32_t Weather::scanTick(int id,uint32_t time) {
    // Stagger the scans to avoid refreshing all three regions at once.
    return (time+id*(DriftMs/Count))/DriftMs;
}

Weather::Cell Weather::locate(int id,uint32_t tick,int left,int scenario) {
    constexpr int latitude[]={129,102,156};
    // Storms track along the high ground on either side of Lake Haven.
    // After dark the trailing cell also sweeps the mountain pass.
    const int valley[]={90,171,scenario==3?81:166};
    const int cx=left+W/2;
    int top=(scenario>=2?valley[id]:latitude[id])+(cx-240)/5-H/2+samples().sway[id][tick%160];
    // The northern cells round the ridge before spilling into the gap.
    if (scenario>=2 && (id==0 || (scenario==3 && id==2)))
        top-=std::clamp((cx-188)*3,0,52);
    const int growth=samples().growth[id][tick%120];
    return {left,top,growth,tick};
}

bool Weather::stormAt(Point p,uint32_t time,int scenario) {
    const int x=int(roundf(p.x)),y=int(roundf(p.y));
    if (x<0 || x>=Width || y<MapTop || y>=MapBottom) return false;
    for (int i=0;i<Count;++i) {
        const uint32_t tick=scanTick(i,time);
        const int left=leftEdge(i,tick,scenario);
        if (x<left || x>=left+W) continue;
        const Cell c=locate(i,tick,left,scenario);
        if (y>=c.y && y<c.y+H && samples().level(i,x-c.x,y-c.y,c.growth)>=Orange) return true;
    }
    return false;
}

uint32_t Weather::passOpens(uint32_t time,int scenario) {
    if (scenario<2) return time;
    // Cells update in turn. The first clear scan is shared by the countdown,
    // the clearance interlock and the radar, even if the overlay is hidden.
    constexpr uint32_t scan=DriftMs/Count;
    uint32_t at=time;
    while (at-time<ForecastMs && stormAt(lake::Gate,at,scenario))
        at+=scan-at%scan;
    return at;
}

void Weather::update(uint32_t time,bool enabled,Damage& restore,int scenario) {
    if (!enabled && !visible) return;
    auto mark=[&](const Cell& c) {
        const int x0=std::max(c.x,0),x1=std::min(c.x+W,Width);
        const int y0=std::max(c.y,MapTop),y1=std::min(c.y+H,MapBottom);
        if (x0<x1 && y0<y1) restore.mark(x0,y0,x1,y1);
    };
    for (int i=0;i<Count;++i) {
        Cell& c=cells[i];
        const uint32_t tick=scanTick(i,time);
        if (visible==enabled && c.tick==tick && sector==scenario) continue;
        if (visible) mark(c);
        if (!enabled) continue;
        c=locate(i,tick,leftEdge(i,tick,scenario),scenario);
        mark(c);
    }
    visible=enabled;
    sector=scenario;
}

void Weather::compose(Color* frame,Box b,WxRenderer renderer) const {
    if (!visible) return;
    const auto& echoes=samples();
    for (int i=0;i<Count;++i) {
        const Cell& c=cells[i];
        const int left=std::max(c.x,b.x),right=std::min(c.x+W,b.x+b.w);
        if (left>=right) continue;
        const int top=std::max({c.y,b.y,MapTop}),bottom=std::min({c.y+H,b.y+b.h,MapBottom});
        for (int y=top;y<bottom;++y) {
            const int v=y-c.y;
            Color* row=frame+y*Width;
            // The compass fade depends on screen coordinates. Keep it and
            // single edge pixels in C++ even on an odd, clipped tile run.
            const auto drawPixel=[&](int x) __attribute__((always_inline)) {
                const int index=echoes.level(i,x-c.x,v,c.growth);
                if (index>=0) row[x]=blend(row[x],levels[index],x,y);
            };
            int end=right;
            if (renderer==WxRenderer::Hybrid) {
                int first=y<FadeBottom?std::max(left,FadeRight):left;
                first+=(first-c.x)&1;
                if (first+1<right) {
                    const int col=(first-c.x)/2,pairs=(right-first)/2;
                    const auto& grid=echoes.data[i];
                    atc_weather_pairs(row+first,grid[v/2]+col,grid[(v+1)/2]+col,
                                      pairs,c.growth-18,packed.data());
                    if (first+2*pairs<right) drawPixel(right-1);
                    end=first;
                }
            }
            for (int x=left;x<end;++x) drawPixel(x);
        }
    }
}

void WxBenchmark::compare(WxRenderer requested,const Color* map,Color* frame,Color* scratch,
                          uint32_t (*clockUs)()) {
    selected=WxRenderer::Cpp;
    cppUs=hybridUs=0;
    if (!scratch) {
        status=Status::NoMemory;
        return;
    }
    constexpr size_t bytes=Width*Height*sizeof(Color);
    constexpr uint32_t times[]={0,30000,60000};
    static_assert(Runs==2*std::size(times));
    Weather scene;
    Damage unused;
    // Discard one warm-up pair. Swap both order and PSRAM buffers for each
    // snapshot on its second pass. Leave the live weather cache untouched.
    for (int i=0;i<=Runs;++i) {
        scene.update(times[i%std::size(times)],true,unused);
        auto render=[&](WxRenderer mode,Color* dst) {
            std::memcpy(dst,map,bytes);
            const uint32_t start=clockUs();
            scene.compose(dst,{0,MapTop,Width,MapBottom-MapTop},mode);
            return clockUs()-start;
        };
        uint32_t cpp,hybrid;
        if (i%2==0) {
            hybrid=render(WxRenderer::Hybrid,scratch);
            cpp=render(WxRenderer::Cpp,frame);
        } else {
            cpp=render(WxRenderer::Cpp,scratch);
            hybrid=render(WxRenderer::Hybrid,frame);
        }
        if (std::memcmp(frame,scratch,bytes)!=0) {
            status=Status::Mismatch;
            return;
        }
        if (i>0) {
            cppUs+=cpp;
            hybridUs+=hybrid;
        }
    }
    cppUs/=Runs;
    hybridUs/=Runs;
    status=Status::Matched;
    selected=requested;
}
} // namespace atc
