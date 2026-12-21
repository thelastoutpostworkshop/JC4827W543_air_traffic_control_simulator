#include "Menu.h"
#include "AboutAssets.h"
#include "../Version.h"

namespace atc {
namespace {
constexpr Color mint=rgb(0x52e2cc), white=rgb(0xf3f6fa), soft=rgb(0xc8d3df);
constexpr Color border=rgb(0x26535a), surface=rgb(0x102836);

// The Workshop's hexagonal mountain mark, scaled to the display header.
void workshop(Canvas& g) {
    constexpr Point badge[]={{31,8},{47,17},{47,36},{31,45},{15,36},{15,17}};
    g.polygon(badge,6,rgb(0x09242a));
    for (int i=0;i<6;++i) {
        auto a=badge[i],b=badge[(i+1)%6];
        g.line(a.x,a.y,b.x,b.y,mint,2);
    }
    constexpr Point peaks[]={{18,33},{26,19},{31,26},{35,21},{45,34},{18,34}};
    g.polygon(peaks,6,mint);
    g.dot(33,16,1.8f,white);
    g.line(24,30,27,26,surface,2);
    g.line(27,26,30,31,surface,2);
    g.line(34,31,36,28,surface,2);
    g.line(36,28,38,31,surface,2);
    g.line(29,38,33,38,mint,2);
}

void portrait(Canvas& g) {
    using namespace about;
    static_assert(sizeof(Portrait)/sizeof(Portrait[0])==PortraitSize*PortraitSize);
    constexpr int x=15,y=64,r=10;
    g.roundRect({x-1,y-1,PortraitSize+2,PortraitSize+2},r+1,border);
    for (int j=0;j<PortraitSize;++j) {
        const int dy=j<r?r-j:j>=PortraitSize-r?j-(PortraitSize-r-1):0;
        int inset=0;
        while ((r-inset)*(r-inset)+dy*dy>r*r) ++inset;
        for (int i=inset;i<PortraitSize-inset;++i)
            g.pixel(x+i,y+j,Portrait[j*PortraitSize+i]);
    }
}

void website(Canvas& g) {
    using namespace about;
    constexpr int modules=sizeof(Website)/sizeof(Website[0]);
    constexpr int scale=2,margin=4*scale,side=modules*scale+2*margin;
    constexpr int x=Width-side-14,y=Height-side-14;
    static_assert(x>=376 && y>=164);
    g.roundRect({x,y,side,side},5,rgb(0xffffff));
    for (int j=0;j<modules;++j)
        for (int i=0;i<modules;++i)
            if ((Website[j]>>i)&1u)
                g.rect({x+margin+i*scale,y+margin+j*scale,scale,scale},rgb(0x000000));
}
} // namespace

void drawAbout(Canvas& g) {
    workshop(g);
    g.text(59,32,"The Last Outpost Workshop",Font::Title,white);
    g.roundRect(AboutBack,8,surface);
    g.line(401,21,395,27,mint,2);
    g.line(395,27,401,33,mint,2);
    g.text(414,32,"Back",Font::Bold,white);
    g.rect({14,53,452,1},border);
    g.rect({14,53,67,2},mint);

    portrait(g);
    g.text(184,80,"From props to programming",Font::Title,mint);
    g.text(184,105,"I started coding to bring my Star Wars",Font::Body,white);
    g.text(184,125,"props to life. Now I share Arduino and",Font::Body,white);
    g.text(184,145,"ESP32 projects on YouTube and GitHub.",Font::Body,white);

    g.text(184,189,"Explore Maker Tools",Font::Bold,white);
    g.text(184,208,"Scan with your phone",Font::Body,soft);
    g.line(338,194,363,194,mint,2);
    g.line(357,188,363,194,mint,2);
    g.line(357,200,363,194,mint,2);
    website(g);

    g.rect({14,228,350,1},border);
    for (int i=0;i<3;++i) g.line(17+i*6,253,23+i*6,243,mint,3);
    g.text(45,254,"Tower Control",Font::Title,white);
    constexpr char version[]="Version " ATC_VERSION;
    g.text(364-g.measure(version,Font::Bold),253,version,Font::Bold,mint);
}
} // namespace atc
