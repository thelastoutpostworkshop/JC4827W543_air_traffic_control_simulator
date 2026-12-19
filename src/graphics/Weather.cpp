#include "Weather.h"
#include <algorithm>
#include <cmath>

namespace atc {
namespace {
constexpr int W=148,H=96;
constexpr int Columns=W/2+1,Rows=H/2+1;
constexpr uint32_t DriftMs=390;
constexpr int Span=660;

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
    Echoes() {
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
};

struct Band { Color ink; int alpha; };
constexpr Band levels[]={
    {rgb(0x0c674e),14},{rgb(0x009954),17},{rgb(0x00c662),20},{rgb(0x4cde50),21},
    {rgb(0x9bec47),20},{rgb(0xffeb43),23},{rgb(0xffcb24),24},{rgb(0xff831e),25},
    {rgb(0xff4232),26},{rgb(0xf52348),27},{rgb(0xcb1646),28},{rgb(0xff5461),28}
};

Color blend(Color base,Band band,int x,int y) {
    // Keep the runway and its markings legible when a cell passes over it.
    int a=band.alpha;
    if (x>170 && x<313 && std::abs(4*(x-242)+9*(y-121))<99) a/=3;
    // Fade behind the compass and scale without cutting a rectangular
    // hole out of a storm as it leaves the northwest corner.
    if (x<98 && y<109) {
        const int edge=std::clamp(std::max(x-72,y-84),0,24);
        a=a*(8+edge)/32;
    }
    const uint32_t rb=((band.ink&0xf81f)*a+(base&0xf81f)*(32-a)+0x8010)>>5;
    const uint32_t g=((band.ink&0x07e0)*a+(base&0x07e0)*(32-a)+0x200)>>5;
    return Color((rb&0xf81f)|(g&0x07e0));
}
} // namespace

void Weather::update(uint32_t time,bool enabled,Damage& restore) {
    if (!enabled && !visible) return;
    constexpr int origin[]={389,127,576};
    constexpr int latitude[]={129,102,156};
    auto mark=[&](const Cell& c) {
        const int x0=std::max(c.x,0),x1=std::min(c.x+W,Width);
        const int y0=std::max(c.y,MapTop),y1=std::min(c.y+H,MapBottom);
        if (x0<x1 && y0<y1) restore.mark(x0,y0,x1,y1);
    };
    for (int i=0;i<Count;++i) {
        // Stagger the scans to avoid refreshing all three regions at once.
        Cell& c=cells[i];
        const uint32_t tick=(time+i*(DriftMs/Count))/DriftMs;
        if (visible==enabled && c.tick==tick) continue;
        if (visible) mark(c);
        if (!enabled) continue;
        constexpr int margin=(Span-Width)/2;
        const int cx=(origin[i]+Span+margin-int(tick%Span))%Span-margin;
        c.x=cx-W/2;
        c.y=latitude[i]+(cx-240)/5-H/2+int(roundf(7*sinf((tick%160)*0.03926991f+i)));
        c.growth=int(roundf(13*sinf((tick%120)*0.05235988f+i*2)));
        c.tick=tick;
        mark(c);
    }
    visible=enabled;
}

void Weather::compose(Color* frame,Box b) const {
    if (!visible) return;
    static const Echoes echoes;
    for (int i=0;i<Count;++i) {
        const Cell& c=cells[i];
        const int left=std::max(c.x,b.x),right=std::min(c.x+W,b.x+b.w);
        if (left>=right) continue;
        const int top=std::max({c.y,b.y,MapTop}),bottom=std::min({c.y+H,b.y+b.h,MapBottom});
        for (int y=top;y<bottom;++y) {
            const int v=y-c.y;
            const auto* a=echoes.data[i][v/2];
            const auto* d=echoes.data[i][v/2+(v&1)];
            Color* row=frame+y*Width;
            for (int x=left;x<right;++x) {
                const int u=x-c.x,p=u/2,q=p+(u&1);
                const int strength=(a[p]+a[q]+d[p]+d[q])/4+c.growth;
                if (strength<18) continue;
                const int index=std::min(11,(strength-18)/15);
                row[x]=blend(row[x],levels[index],x,y);
            }
        }
    }
}
} // namespace atc
