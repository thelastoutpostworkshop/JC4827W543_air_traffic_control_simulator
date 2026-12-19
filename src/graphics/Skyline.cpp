#include "Menu.h"
#include <algorithm>

namespace atc {
namespace {
constexpr Color ink=rgb(0x061726),ice=rgb(0xe5faff),gold=rgb(0xffc05c);

Color mix(uint32_t a,uint32_t b,int t) {
    auto channel=[&](int shift) {
        return ((((a>>shift)&255)*(100-t)+((b>>shift)&255)*t)/100)<<shift;
    };
    return rgb(channel(16)|channel(8)|channel(0));
}

template<int N>
void silhouette(Canvas& g,const Point (&outline)[N],Color fill) {
    g.polygon(outline,N,fill);
    for (int i=0;i<N;++i) {
        const auto a=outline[i],b=outline[(i+1)%N];
        g.line(a.x,a.y,b.x,b.y,fill);
    }
}

void tower(Canvas& g,bool night) {
    constexpr Point stem[]={{262,105},{266,60},{278,60},{282,105}};
    silhouette(g,stem,ink);
    g.line(277,66,280,101,rgb(0x274868),2);
    g.line(280,78,281,101,night?rgb(0x529cc9):gold);
    for (int y:{71,79,87}) g.rect({272,y,2,3},gold);
    g.rect({258,59,28,7},ink);
    g.line(253,59,291,59,ink,2);
    constexpr Point cab[]={{260,58},{255,46},{289,46},{284,58}};
    silhouette(g,cab,ink);
    constexpr Point windows[]={{261,55},{258,48},{286,48},{283,55}};
    silhouette(g,windows,night?rgb(0x47d2ee):rgb(0x568fad));
    for (int i=-2;i<=2;++i) g.line(272+5*i,48,272+4*i,56,ink,1.5f);
    g.line(252,45,292,45,ink,3.5f);
    g.rect({263,39,17,5},ink);
    g.line(267,39,267,33,ink,2);
    g.line(274,39,274,22,ink,1.5f);
    g.line(281,44,281,31,ink,1);
    g.dot(274,22,2.2f,rgb(0xff5a54));
    g.dot(274,22,1,ice);
    g.line(266,61,285,61,rgb(0x357198));
}

// The airliner banks slightly on climb-out. Layer the far wing behind
// the cabin and the near engine below it to keep the silhouette legible.
void airliner(Canvas& g,bool night) {
    const Color shade=rgb(0x102a48),hull=night?rgb(0x83bcd5):rgb(0xf2faff);
    constexpr Point wing[]={{381,42},{338,29},{346,28},{397,39}};
    constexpr Point fin[]={{341,51},{324,31},{331,30},{357,47}};
    constexpr Point body[]={{328,54},{345,50},{410,32},{419,31},{426,33},
                            {430,35},{426,38},{414,42},{369,54},{346,57}};
    constexpr Point belly[]={{337,55},{367,51},{424,36},{430,35},{426,38},
                             {414,42},{369,54},{346,57}};
    constexpr Point nearWing[]={{386,43},{406,40},{359,72},{350,73},{374,50}};
    constexpr Point tail[]={{342,52},{354,51},{328,66},{324,66}};
    silhouette(g,wing,shade);
    silhouette(g,fin,rgb(0x137fa1));
    g.line(332,37,342,42,ice,2);
    silhouette(g,body,hull);
    silhouette(g,belly,shade);
    g.line(414,34,422,32,ink,1.8f);
    for (int i=0;i<15;++i) g.dot(352+4*i,51-i*1.06f,0.95f,shade);
    silhouette(g,tail,shade);
    silhouette(g,nearWing,shade);
    g.line(350,73,358,71,rgb(0x43e8ed),1.4f);
    g.line(386,54,399,51,ink,6);
    g.line(386,52,398,49,hull,1.6f);
    g.line(398,49,400,54,rgb(0x4e7789),2);
    g.dot(350,73,1.5f,rgb(0xff644b));
    g.dot(429,36,1.5f,ice);
}
} // namespace

void skyline(Canvas& g,int scenario) {
    const bool night=scenario%2,lake=scenario>=2;
    g.clip(0,109);
    const uint32_t top=night?0x091633:0x10699c,mid=night?0x244378:0x68cde2;
    const uint32_t horizon=night?0x8d729d:0xffb56b;
    for (int y=0;y<109;++y) {
        Color sky=y<49?mix(top,mid,100*y/49):mix(mid,horizon,std::min(100,100*(y-49)/43));
        g.rect({0,y,Width,1},sky);
    }
    if (night) {
        for (int i=0;i<46;++i) g.pixel(219+(i*73)%261,(i*i*19+13*i)%69,ice,70+i*33%175);
        g.dot(447,25,12,ice);
        g.dot(442,21,11,rgb(0x162d54));
    } else {
        g.dot(432,72,20,rgb(0xffdf9b));
        g.dot(432,72,16,rgb(0xfff9d6));
        for (int i=0;i<12;++i) {
            const int x=205+i*71%265,y=40+i*47%41;
            g.line(x,y,x+8+i*23%34,y,rgb(0xffe4b4),0.75f);
        }
    }
    const Point hills[]={{208,97},{247,77},{282,88},{309,lake?56.f:78.f},{334,81},
        {348,78},{377,91},{421,lake?68.f:86.f},{435,81},{481,lake?57.f:78.f},{481,108},{208,108}};
    silhouette(g,hills,night?rgb(0x253557):rgb(0x537695));
    g.rect({0,92,Width,19},night?rgb(0x162747):rgb(0x244768));
    if (!lake) {
        for (int i=0;i<43;++i) {
            const int x=215+i*7,h=4+(i*31+i*i*17)%12;
            g.rect({x,96-h,6,h},rgb(0x112c47));
            for (int j=0;j<h-4;j+=4) g.pixel(x+2,98-h+j,gold);
        }
    } else {
        for (int i=0;i<27;++i) g.rect({308+i*47%169,93+i*23%9,5+i%13,1},rgb(0x56869e));
    }
    tower(g,night);
    g.rect({0,101,Width,8},ink);
    g.rect({278,96,70,6},ink);
    g.rect({284,94,52,2},ink);
    for (int i=0;i<13;++i) g.rect({282+5*i,98,3,1},gold);
    for (int x=248;x<480;x+=9) g.dot(x,103,1,x%2?gold:ice);
    airliner(g,night);
    // Grade the left of the sky for the white title and rank.
    for (int x=0;x<266;++x) {
        const int alpha=x<226?238-x/3:163*(266-x)/40;
        for (int y=0;y<109;++y) g.pixel(x,y,ink,alpha);
    }
    g.clip();
}
} // namespace atc
