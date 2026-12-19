#include "Map.h"
#include "../simulation/Airfield.h"
#include <algorithm>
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

// Port Alder's runway 07 approaches from the southwest.
Point portField(float u, float v) {
    return {242+0.9135f*u+0.4067f*v,121-0.4067f*u+0.9135f*v};
}

void airport(Canvas& g,bool lakeside,bool night) {
    auto field=[&](float u,float v) {
        return lakeside?lake::field(u,v):portField(u,v);
    };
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
    if (lakeside) {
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
            auto p=lakeside?field(u+11,22):field(u,-24);
            lamp(g,int(roundf(p.x)),int(roundf(p.y)),rgb(0xffdc92),245);
        }
    }

    // Lake Haven's final starts at PASS. Extending the guide beyond the
    // gate would suggest an approach from over the western mountains.
    for (int sign : {-1,1}) {
        if (lakeside && sign<0) {
            for (int side : {-1,1})
                strip(-62,3*side,lake::GateU,8*side,night?rgb(0x507fa3):rgb(0x66a4ad),1);
            for (float u=lake::GateU+4;u<-63;u+=8)
                strip(u,0,u+4,0,rgb(0x94d9df),1.3f);
            continue;
        }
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

// Smooth, repeatable variation along the ridge and across its slopes.
// The map is generated once when switching airports or lighting.
int reliefNoise(int u,int v,int span) {
    auto sample=[](unsigned a,unsigned b) {
        uint32_t n=a*0x68e31da4u+b*0x1b56c4e9u;
        n^=n>>13;
        n*=0x85ebca6bu;
        return int(n>>24)-128;
    };
    const int x=u/span,y=v/span,dx=u%span,dy=v%span;
    const int a=sample(x,y)*(span-dx)+sample(x+1,y)*dx;
    const int b=sample(x,y+1)*(span-dx)+sample(x+1,y+1)*dx;
    return (a*(span-dy)+b*dy)/(span*span);
}

void mountains(Canvas& g,bool west,bool night) {
    constexpr Color dayBands[]={rgb(0x183b45),rgb(0x1d4549),rgb(0x24504f),rgb(0x305555),
        rgb(0x3a595a),rgb(0x475f62),rgb(0x556870),rgb(0x758790),rgb(0x97a5a9)};
    constexpr Color nightBands[]={rgb(0x0d1f32),rgb(0x102436),rgb(0x14293d),rgb(0x172e41),
        rgb(0x1a3448),rgb(0x213a50),rgb(0x2a4359),rgb(0x344e64),rgb(0x47617a)};
    const Color* bands=night?nightBands:dayBands;
    // Light each height sample from the northwest, then interpolate
    // between two rows. No screen-sized elevation map needs to be stored.
    // The western ridge runs north/south. The other lies above the city.
    int16_t row[2][33],prev[33];
    const int length=west?MapBottom-MapTop:Width-270;
    for (int v=0;v<length+3;v+=3) {
        const auto* a=row[(v/3+1)%2];
        auto* b=row[(v/3)%2];
        const int y=v+(west?480:329); // Different terrain samples on each shore.
        const int axis=(west?40:v/6-12)+reliefNoise(0,y,38)/6+reliefNoise(0,y,14)/17;
        int leftHeight=0;
        for (int i=0;i<=32;++i) {
            const int u=3*i;
            const int rock=reliefNoise(u,y,24)/2+reliefNoise(u,y,9)/6+reliefNoise(u,y,3)/18;
            const int h=98-2*std::abs(u-axis)+rock-(west?0:std::max(0,55-v));
            const int slope=(i?h-leftHeight:0)+(v?h-prev[i]:0);
            b[i]=h+std::clamp(slope,-25,25);
            prev[i]=h;
            leftHeight=h;
        }
        if (!v) continue;
        for (int j=0;j<3;++j) {
            int left=a[0]*(3-j)+b[0]*j;
            for (int i=0;i<32;++i) {
                const int right=a[i+1]*(3-j)+b[i+1]*j;
                for (int k=0;k<3;++k) {
                    const int u=i*3+k,t=v-3+j;
                    const int h=(left*(3-k)+right*k)/9;
                    if (h<=0 || (west && u>=95)) continue;
                    const int band=std::min(h/18,8);
                    g.pixel(west?u:270+t,MapTop+(west?t:u),bands[band]);
                }
                left=right;
            }
        }
    }
}

void lakeHaven(Canvas& g,bool night) {
    const Color forest=night?rgb(0x0e1d32):rgb(0x193f48);
    const Color water=night?rgb(0x041224):rgb(0x092a41);
    const Color bank=night?rgb(0x2a4661):rgb(0x356678);
    const Color avenue=night?rgb(0x20314a):rgb(0x294356);
    g.rect({0,MapTop,Width,MapBottom-MapTop},night?rgb(0x0c1a31):rgb(0x183448));
    mountains(g,true,night);
    mountains(g,false,night);

    // A street grid follows the river to the terminal, bending at the marina.
    for (int i=0;i<18;++i) {
        g.line(310+9*i,106-i,348+9*i,227-i,avenue,0.75f);
        g.line(305,120+7*i,485,65+7*i,avenue,0.75f);
    }
    if (night) {
        windows(g,293,107,17,5);
        windows(g,368,114,20,5);
        windows(g,337,152,29,8);
        windows(g,302,183,12,9);
        windows(g,407,197,14,8);
        windows(g,99,119,3,6);
        windows(g,206,53,14,8);
    }
    static constexpr Point river[]={{212,219},{258,203},{297,193},{315,179},{319,168},
        {333,160},{355,160},{371,151},{404,148},{421,156},{431,156},{458,141},{484,147}};
    outline(g,river,bank,12);
    outline(g,river,water,10);
    static constexpr Point lake[]={{108,21},{118,43},{112,63},{119,75},{105,97},{115,109},
        {120,135},{137,145},{134,152},{118,160},{107,175},{108,191},{119,200},{116,210},
        {104,228},{274,229},{264,217},{246,206},{246,198},{223,193},{215,181},{196,176},
        {189,161},{177,159},{172,149},{159,144},{151,129},{154,118},{170,111},{175,96},
        {187,81},{183,72},{197,61},{201,53},{193,48},{174,41},{151,42},{142,19}};
    fill(g,lake,water);
    outline(g,lake,night?rgb(0x102b42):rgb(0x1a495e),7);
    outline(g,lake,bank,1.3f);
    static constexpr Point key[]={{129,89},{139,88},{143,101},{134,118},{128,114},
        {131,104},{125,97},{129,89}};
    fill(g,key,forest);
    outline(g,key,bank,1.4f);
    static constexpr Point reef[]={{146,176},{164,179},{162,189},{146,196},
        {128,196},{124,188},{138,185},{146,176}};
    fill(g,reef,forest);
    outline(g,reef,bank,1.4f);

    static constexpr Point shore[]={{102,24},{107,54},{104,78},{99,103},{105,131},
        {112,143},{107,158},{99,172},{99,187},{107,206},{100,224}};
    road(g,shore,rgb(0x45626c),1.7f,night);
    static constexpr Point drive[]={{190,24},{192,36},{244,53},{268,78},{293,69},
        {315,72},{339,103},{354,118},{371,121},{426,104},{483,101}};
    road(g,drive,rgb(0x3e5b6c),1.8f,night);
    static constexpr Point highway[]={{262,227},{285,208},{305,205},{320,191},{322,176},
        {338,138},{351,127},{354,118},{384,92},{403,90},{439,102},{455,126},{455,151},
        {464,175},{483,184}};
    road(g,highway,rgb(0x405e72),2.3f,night);
    static constexpr Point link[]={{110,140},{134,134},{158,123},{171,124},{189,143},
        {208,164},{235,171},{254,181},{281,189},{316,194}};
    road(g,link,rgb(0x4d6a79),1.9f,night);
    static constexpr Point marina[]={{235,171},{242,164},{240,158}};
    road(g,marina,rgb(0x4d6a79),1.9f,night);

    // The ticks point into the restricted high ground.
    const Color limit=night?rgb(0xb38466):rgb(0xcaa170);
    g.line(95,MapTop,95,MapBottom,limit,0.8f);
    for (int y=MapTop;y<MapBottom;y+=9) g.line(90,y+5,95,y,limit,1);
    constexpr Point peaks[]={{21,126},{32,114},{36,119},{44,108},{57,126},{21,126}};
    constexpr Color ink=rgb(0x09182c);
    const Color label=night?rgb(0xb79e87):rgb(0xebcf99);
    fill(g,peaks,ink);
    outline(g,peaks,ink,3);
    outline(g,peaks,label,1.2f);
    g.line(36,119,32,125,label,1.2f);
    g.text(19,142,"RIDGE",Font::Small,ink);
    g.text(19,141,"RIDGE",Font::Small,label);
}
} // namespace

void drawMap(Canvas& g) { drawMap(g,0); }

void drawMap(Canvas& g,int scenario) {
    g.clip(MapTop,MapBottom);
    const bool night=scenario==1 || scenario==3;
    const bool lakeside=scenario==2 || scenario==3;
    if (lakeside) lakeHaven(g,night);
    else portAlder(g,night);
    const Point center=lakeside?lake::Center:portField(0,0);
    for (int r : {61,122,183})
        g.circle(center.x,center.y,r,night?rgb(0x355172):rgb(0x456475),0.75f);
    // The scale and north marker share a clear corner outside the traffic paths.
    const Color scale=rgb(0xb2cddd);
    if (lakeside) {
        // Shade the upper-left corner where terrain rises behind the scale.
        for (int x=0;x<84;++x) for (int y=MapTop;y<96;++y)
            g.pixel(x,y,rgb(0x07182c),std::min({84-x,96-y,22})*6);
    }
    g.text(27,79,"2 NM",Font::Small,scale);
    g.line(11,84,72,84,scale);
    g.line(11,80,11,84,scale);
    g.line(72,80,72,84,scale);
    airport(g,lakeside,night);
    g.text(11,48,"N",Font::Small,rgb(0xa4bdcd));
    const Point north[]={{15,52},{21,68},{15,64},{9,68}};
    g.polygon(north,4,rgb(0xb4cbdc));
    g.line(15,53,15,64,rgb(0x577c98));
    g.clip();
}
} // namespace atc
