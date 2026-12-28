#include "Menu.h"
#include "AboutAssets.h"
#include "../BuildConfig.h"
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

// Fit whole pixels per module, including four clear modules on each side.
template<int maxSide,int modules>
void qr(Canvas& g,const uint64_t (&rows)[modules]) {
    constexpr int scale=maxSide/(modules+8),margin=4*scale,side=(modules+8)*scale;
    static_assert(scale>=2 && modules<=64);
    constexpr int x=Width-side-14,y=Height-side-14;
    g.roundRect({x,y,side,side},5,rgb(0xffffff));
    for (int j=0;j<modules;++j)
        for (int i=0;i<modules;++i)
            if ((rows[j]>>i)&1u)
                g.rect({x+margin+i*scale,y+margin+j*scale,scale,scale},rgb(0x000000));
}

void help(Canvas& g) {
    g.text(15,91,"Scan to open GitHub",Font::Title,mint);
    g.line(220,85,258,85,mint,2);
    g.line(252,79,258,85,mint,2);
    g.line(252,91,258,85,mint,2);
    g.text(15,119,"Read the guide or open an issue",Font::Body,white);
    g.text(15,141,"to get help, report a problem",Font::Body,white);
    g.text(15,163,"or suggest an improvement.",Font::Body,white);

    g.roundRect({14,187,251,71},9,surface);
    g.text(27,214,"Tower Control " ATC_VERSION,Font::Bold,white);
    g.text(27,239,ATC_RESISTIVE?"JC4827W543R  /  Resistive":"JC4827W543C  /  Capacitive",Font::Body,soft);
    qr<184>(g,about::Help);
}
} // namespace

void drawAbout(Canvas& g,Page page) {
    workshop(g);
    g.text(59,32,page==Page::Help?"Help & feedback":"The Last Outpost Workshop",Font::Title,white);
    g.roundRect(AboutBack,8,surface);
    g.line(401,21,395,27,mint,2);
    g.line(395,27,401,33,mint,2);
    g.text(414,32,"Back",Font::Bold,white);
    g.rect({14,53,452,1},border);
    g.rect({14,53,67,2},mint);

    if (page==Page::Help) {
        help(g);
        return;
    }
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
    qr<90>(g,about::Website);

    g.text(15,239,"Tower Control",Font::Title,white);
    g.text(15,259,"Version " ATC_VERSION,Font::Bold,mint);
    g.roundRect(AboutHelp,8,mint);
    g.text(197,249,"Help & feedback",Font::Bold,surface);
    g.line(345,238,351,244,surface,2);
    g.line(351,244,345,250,surface,2);
}
} // namespace atc
