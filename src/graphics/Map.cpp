#include "Map.h"
#include <cmath>
#include <initializer_list>

namespace atc {
namespace {
template<int N>
void outline(Canvas& g, const Point (&p)[N], Color c, float weight=1) {
    for (int i=1;i<N;++i) g.line(p[i-1].x,p[i-1].y,p[i].x,p[i].y,c,weight);
}

template<int N>
void fill(Canvas& g,const Point (&p)[N],Color color) {
    static_assert(N<=64,"Polygon exceeds Canvas capacity");
    g.polygon(p,N,color);
}

// Towns sit well below the brightness of aircraft and the live runway lights.
// Keep the small pools of light in the cached map, independent of frame rate.
void lamp(Canvas& g,int x,int y,Color tint,int intensity) {
    for (int v=-2;v<=2;++v) for (int u=-2;u<=2;++u) {
        const int d=u*u+v*v;
        if (d<=5) g.pixel(x+u,y+v,tint,d?intensity/(d+4):intensity);
    }
}

template<int N>
void road(Canvas& g,const Point (&p)[N],Color day,float width,bool night) {
    if (!night) {
        outline(g,p,day,width);
        return;
    }
    outline(g,p,rgb(0x2a3248),width+2);
    outline(g,p,rgb(0x7c6051),width*0.6f);
    for (int i=1;i<N;++i) {
        const Point a=p[i-1],b=p[i];
        const float dx=b.x-a.x,dy=b.y-a.y;
        const int n=1+int(sqrtf(dx*dx+dy*dy)/7);
        for (int j=0;j<n;++j) {
            const float t=float(j)/n;
            lamp(g,int(a.x+dx*t),int(a.y+dy*t),rgb(0xffcc76),152);
        }
    }
}

// Patches of lit windows, aligned to the local streets. Integer coordinates
// keep them sharp even where there is only room for a few pixels per block.
void windows(Canvas& g,int x,int y,int cols,int rows) {
    uint32_t seed=x+31*y;
    for (int j=0;j<rows;++j) for (int i=0;i<cols;++i) {
        seed=1664525*seed+1013904223;
        if (seed&0x80000000) continue;
        const int px=x+i*5+j*2,py=y+j*6-(i*3)/2;
        const Color tint=(seed&0x10000)?rgb(0xf6c687):rgb(0x9ecaf4);
        lamp(g,px,py,tint,65+int(seed>>24));
        g.pixel(px+2,py-1,tint,108);
    }
}

// Local runway coordinates. The approach threshold is to the southwest.
Point field(float u, float v) {
    return {242+0.9135f*u+0.4067f*v,121-0.4067f*u+0.9135f*v};
}

void airport(Canvas& g,bool lake,bool night) {
    auto strip=[&](float u,float v,float x,float y,Color c,float w) {
        auto a=field(u,v), b=field(x,y);
        g.line(a.x,a.y,b.x,b.y,c,w);
    };
    auto block=[&](float u,float v,float w,float h,Color c) {
        Point p[]={field(u,v),field(u+w,v),field(u+w,v+h),field(u,v+h)};
        g.polygon(p,4,c);
    };
    const Color concrete=night?rgb(0x192e46):rgb(0x314d5f);
    const Color roof=night?rgb(0x416184):rgb(0x8da7b7);
    block(-65,-18,130,39,night?rgb(0x112139):rgb(0x213e4e));
    if (lake) {
        // Twin gates and a separate row of hangars on the lakeside.
        block(-47,12,90,22,concrete);
        block(-14,22,51,8,roof);
        for (int u : {-43,-33,-23}) block(u,21,7,9,roof);
        for (int u : {-9,26}) {
            block(u,17,6,6,roof);
            block(u-6,17,18,3,roof);
        }
    } else {
        block(-36,-36,70,23,concrete);
        block(-31,-32,57,11,night?rgb(0x223e5b):rgb(0x486478));
        block(-27,-30,49,7,roof);
        for (int u : {-25,-3,19}) {
            block(u,-24,4,10,night?roof:rgb(0x7897a8));
            block(u-5,-17,14,3,night?roof:rgb(0x91afbc));
            for (int t=-4;t<=8;t+=4) strip(u+t,-14,u+t,-12,night?rgb(0xffe1a0):rgb(0x94b4c5),1);
        }
    }
    const Color taxi=night?rgb(0x2f547b):rgb(0x869699);
    strip(-54,14,54,14,taxi,2.4f);
    for (int u : {-54,-15,14,54}) strip(u,14,u,0,taxi,2);
    strip(-55,-10,54,-10,taxi,1.7f);
    strip(-55,-10,-55,0,taxi,2);
    strip(54,-10,54,0,taxi,2);
    if (night) {
        for (int u=-54;u<=54;u+=6) {
            for (int v : {-10,14}) {
                auto p=field(u,v);
                lamp(g,int(roundf(p.x)),int(roundf(p.y)),rgb(0x65b4ff),228);
            }
        }
        for (int u=-24;u<=21;u+=3) {
            auto p=lake?field(u+11,22):field(u,-24);
            lamp(g,int(roundf(p.x)),int(roundf(p.y)),rgb(0xffdc92),245);
        }
    }

    // Parallel approach funnels and dashed extensions of the centre line.
    for (int sign : {-1,1}) {
        for (int side : {-1,1})
            strip(62*sign,3*side,245*sign,18*side,night?rgb(0x3b5778):rgb(0x507484),1);
        for (int u=66;u<=240;u+=10)
            strip(sign*u,0,sign*(u+5),0,night?rgb(0x719fc3):rgb(0x8db0bd),1.1f);
    }
    block(-59,-5,118,10,night?rgb(0x98c1df):rgb(0xc6dde1));
    block(-58,-4,116,8,night?rgb(0x142039):rgb(0x26394b));
    for (int u=-46;u<50;u+=8) strip(u,0,u+4,0,rgb(0xedf9fc),1.1f);
    for (int end : {-1,1}) {
        for (int v=-3;v<=3;v+=2) strip(end*56,v,end*50,v,rgb(0xf1fafb),1);
        for (int v : {-5,5}) {
            auto p=field(end*59,v);
            g.dot(p.x,p.y,1.6f,end<0?rgb(0x5ef6c4):rgb(0xffb671));
        }
    }
}

void portAlder(Canvas& g,bool night) {
    g.rect({0,MapTop,Width,MapBottom-MapTop},night?rgb(0x0d1b31):rgb(0x183447));
    static constexpr Point foothills[]={{-3,21},{125,21},{121,43},{92,57},{90,72},{78,80},
        {59,78},{48,91},{45,107},{19,109},{-4,126}};
    fill(g,foothills,night?rgb(0x102137):rgb(0x1b404c));
    static constexpr Point headland[]={{318,10},{480,10},{480,123},{468,120},{452,110},
        {416,107},{412,84},{395,69},{375,68},{363,58},{333,62}};
    fill(g,headland,night?rgb(0x102137):rgb(0x1c414b));
    // Two neighbourhood grids with low-contrast streets and larger arterial roads.
    const Color west=night?rgb(0x1b2b42):rgb(0x234052);
    const Color east=night?rgb(0x1b2b42):rgb(0x244355);
    for (int i=0;i<65;++i) {
        int x=(i*7)%162, y=70+(i*11)%81;
        g.line(x,y,x+39,y-12,west,0.8f);
        g.line(x,y,x+7,y+21,west,0.8f);
        g.line(x+139,y-51,x+178,y-63,east,0.8f);
        g.line(x+151,y-93,x+158,y-72,east,0.8f);
    }
    if (night) {
        windows(g,6,113,25,7);
        windows(g,85,55,7,7);
        windows(g,77,132,17,7);
        windows(g,163,48,27,9);
        windows(g,336,31,21,6);
        windows(g,332,99,12,6);
    }
    static constexpr Point river[]={{69,22},{83,46},{112,63},{135,65},{160,79},{165,104},
        {156,114},{161,133},{154,159},{165,181},{159,192}};
    outline(g,river,night?rgb(0x263c5a):rgb(0x295369),7);
    outline(g,river,night?rgb(0x060e20):rgb(0x0c273c),5);
    static constexpr Point arterial[]={{-1,131},{32,118},{70,114},{93,103},{113,103},{136,88},
        {162,86},{178,93},{193,94},{222,84},{258,61},{298,51},{355,52},
        {368,58},{386,56},{429,36},{460,34},{481,44}};
    road(g,arterial,rgb(0x395768),2.1f,night);
    static constexpr Point ring[]={{98,20},{103,42},{122,51},{141,55},{152,67},{152,82},
        {142,100},{120,111},{117,129},{122,153},{116,170}};
    road(g,ring,rgb(0x375361),1.6f,night);
    static constexpr Point bay[]={{-8,146},{21,138},{29,142},{46,137},{59,139},{79,150},
        {83,156},{99,157},{112,165},{119,165},{120,171},{145,172},{151,179},
        {166,180},{179,169},{199,178},{231,165},{253,158},{269,149},{272,139},
        {291,131},{306,129},{318,117},{326,118},{335,129},{352,130},{358,142},
        {366,143},{368,150},{392,145},{395,135},{414,133},{421,116},{437,105},
        {435,97},{422,89},{422,78},{447,77},{469,67},{489,66},{490,230},{-8,230}};
    fill(g,bay,night?rgb(0x060e20):rgb(0x0a2238));
    outline(g,bay,night?rgb(0x102441):rgb(0x1f4055),6);
    outline(g,bay,night?rgb(0x2a4262):rgb(0x326177),1.2f);
    static constexpr Point island[]={{278,232},{293,204},{318,197},{330,196},{340,185},
        {359,184},{376,172},{392,174},{407,167},{421,178},{430,182},{433,200},
        {419,204},{410,199},{390,212},{381,232}};
    fill(g,island,night?rgb(0x101e34):rgb(0x193b48));
    outline(g,island,night?rgb(0x2a4262):rgb(0x325568),1.3f);
    static constexpr Point quay[]={{313,216},{329,203},{367,195},{391,184},{416,182}};
    road(g,quay,rgb(0x315362),1.5f,night);
    if (night) {
        windows(g,332,203,13,3);
        static constexpr Point bridge[]={{368,58},{364,82},{348,101},{349,126},{358,197}};
        road(g,bridge,rgb(0x385d6e),2.3f,true);
    } else g.line(349,126,357,187,rgb(0x385d6e),2.3f);
}

void lakeHaven(Canvas& g,bool night) {
    // The airfield sits on a peninsula on the eastern shore of a long lake.
    // Several bands of relief trace the ridge above the western shore.
    const Color forest=night?rgb(0x0e1d32):rgb(0x193f48);
    const Color ridge=night?rgb(0x18293e):rgb(0x2b5158);
    const Color water=night?rgb(0x041224):rgb(0x092a41);
    const Color bank=night?rgb(0x2a4661):rgb(0x356678);
    const Color avenue=night?rgb(0x20314a):rgb(0x294356);
    g.rect({0,MapTop,Width,MapBottom-MapTop},night?rgb(0x0c1a31):rgb(0x183448));
    static constexpr Point west[]={{-5,230},{42,230},{55,209},{71,201},{62,184},{71,158},
        {67,135},{72,121},{65,109},{83,105},{86,82},{96,78},{98,50},{114,46},{120,15},{-5,15}};
    fill(g,west,forest);
    static constexpr Point divide[]={{-5,199},{16,182},{21,165},{32,161},{27,142},{40,123},
        {36,107},{50,98},{50,90},{69,80},{71,65},{90,54},{88,45},{94,35},{91,11},{-5,11}};
    fill(g,divide,ridge);
    for (int offset : {0,14,28}) {
        for (unsigned i=1;i+1<sizeof(divide)/sizeof(Point);++i) {
            const auto a=divide[i-1],b=divide[i];
            g.line(a.x-offset,a.y-offset/2,b.x-offset,b.y-offset/2,
                   night?rgb(0x20314a):rgb(0x335a61));
        }
    }
    static constexpr Point east[]={{257,10},{275,44},{308,54},{335,71},{368,75},{380,87},
        {410,85},{436,102},{483,104},{483,10}};
    fill(g,east,forest);
    static constexpr Point crest[]={{325,10},{350,38},{348,47},{365,52},{385,50},
        {401,63},{411,59},{422,69},{464,70},{485,80},{485,10}};
    fill(g,crest,ridge);

    // A street grid follows the river to the terminal, bending at the marina.
    for (int i=0;i<18;++i) {
        g.line(297+9*i,113-i,331+9*i,227-i,avenue,0.75f);
        g.line(290,125+7*i,485,66+7*i,avenue,0.75f);
    }
    if (night) {
        windows(g,278,110,21,6);
        windows(g,368,114,20,5);
        windows(g,337,152,29,8);
        windows(g,302,183,12,9);
        windows(g,407,197,14,8);
        windows(g,76,123,6,7);
        windows(g,179,40,18,8);
    }
    static constexpr Point river[]={{212,219},{258,195},{297,193},{315,179},{319,168},
        {333,160},{355,160},{371,151},{404,148},{421,156},{431,156},{458,141},{484,147}};
    outline(g,river,bank,12);
    outline(g,river,water,10);
    static constexpr Point lake[]={{102,21},{112,43},{107,63},{112,75},{94,97},{102,109},
        {99,135},{107,145},{107,152},{94,160},{79,175},{85,191},{96,200},{86,210},
        {68,228},{260,229},{268,205},{252,195},{262,183},{248,180},{224,184},{216,193},
        {200,191},{191,180},{172,174},{167,162},{151,159},{144,142},{152,130},{168,125},
        {181,113},{201,117},{208,102},{199,93},{206,81},{226,80},{236,67},{226,60},
        {209,61},{194,48},{178,47},{154,18}};
    fill(g,lake,water);
    outline(g,lake,night?rgb(0x102b42):rgb(0x1a495e),7);
    outline(g,lake,bank,1.3f);
    static constexpr Point key[]={{129,74},{138,72},{148,78},{148,91},{159,95},
        {153,105},{134,118},{127,111},{131,103},{125,91},{129,74}};
    fill(g,key,forest);
    outline(g,key,bank,1.4f);
    static constexpr Point reef[]={{131,170},{155,179},{151,192},{139,196},
        {112,196},{107,188},{121,185},{131,170}};
    fill(g,reef,forest);
    outline(g,reef,bank,1.4f);

    static constexpr Point shore[]={{91,24},{92,54},{86,78},{68,103},{71,131},
        {81,143},{74,158},{61,172},{67,187},{49,206},{42,224}};
    road(g,shore,rgb(0x45626c),1.7f,night);
    static constexpr Point drive[]={{190,24},{192,36},{244,53},{268,78},{293,69},
        {315,72},{339,103},{354,118},{371,121},{426,104},{483,101}};
    road(g,drive,rgb(0x3e5b6c),1.8f,night);
    static constexpr Point highway[]={{262,227},{285,208},{305,205},{320,191},{322,176},
        {338,138},{351,127},{354,118},{384,92},{403,90},{439,102},{455,126},{455,151},
        {464,175},{483,184}};
    road(g,highway,rgb(0x405e72),2.3f,night);
    static constexpr Point link[]={{80,141},{99,144},{122,138},{154,124},{171,134},
        {186,167},{206,180},{230,177},{258,162},{303,148},{338,138}};
    road(g,link,rgb(0x4d6a79),1.9f,night);
    static constexpr Point marina[]={{254,165},{250,153},{245,151}};
    road(g,marina,rgb(0x4d6a79),1.9f,night);
}
} // namespace

void drawMap(Canvas& g) { drawMap(g,0); }

void drawMap(Canvas& g,int scenario) {
    g.clip(MapTop,MapBottom);
    const bool night=scenario==1 || scenario==3;
    const bool lake=scenario==2 || scenario==3;
    if (lake) lakeHaven(g,night);
    else portAlder(g,night);
    for (int r : {61,122,183}) g.circle(242,121,r,night?rgb(0x355172):rgb(0x456475),0.75f);
    // The scale and north marker share a clear corner outside the traffic paths.
    const Color scale=rgb(0xb2cddd);
    g.text(27,79,"2 NM",Font::Small,scale);
    g.line(11,84,72,84,scale);
    g.line(11,80,11,84,scale);
    g.line(72,80,72,84,scale);
    airport(g,lake,night);
    g.text(11,48,"N",Font::Small,rgb(0xa4bdcd));
    const Point north[]={{15,52},{21,68},{15,64},{9,68}};
    g.polygon(north,4,rgb(0xb4cbdc));
    g.line(15,53,15,64,rgb(0x577c98));
    g.clip();
}
} // namespace atc
