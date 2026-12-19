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
void coast(Canvas& g, const Point (&p)[N]) {
    g.polygon(p,N,rgb(0x0a2238));
    outline(g,p,rgb(0x1f4055),6);
    outline(g,p,rgb(0x326177),1.2f);
}

// Local runway coordinates. The approach threshold is to the southwest.
Point field(float u, float v) {
    return {242+0.9135f*u+0.4067f*v,121-0.4067f*u+0.9135f*v};
}

void airport(Canvas& g) {
    auto strip=[&](float u,float v,float x,float y,Color c,float w) {
        auto a=field(u,v), b=field(x,y);
        g.line(a.x,a.y,b.x,b.y,c,w);
    };
    auto block=[&](float u,float v,float w,float h,Color c) {
        Point p[]={field(u,v),field(u+w,v),field(u+w,v+h),field(u,v+h)};
        g.polygon(p,4,c);
    };
    // Apron, fingers and three concourses on the north side.
    block(-65,-18,130,39,rgb(0x213e4e));
    block(-36,-36,70,23,rgb(0x314d5f));
    block(-31,-32,57,11,rgb(0x486478));
    block(-27,-30,49,7,rgb(0x8da7b7));
    for (int u : {-25,-3,19}) {
        block(u,-24,4,10,rgb(0x7897a8));
        block(u-5,-17,14,3,rgb(0x91afbc));
        for (int t=-4;t<=8;t+=4) strip(u+t,-14,u+t,-12,rgb(0x94b4c5),1);
    }
    const Color taxi=rgb(0x869699);
    strip(-54,14,54,14,taxi,2.4f);
    for (int u : {-54,-15,14,54}) strip(u,14,u,0,taxi,2);
    strip(-55,-10,54,-10,taxi,1.7f);
    strip(-55,-10,-55,0,taxi,2);
    strip(54,-10,54,0,taxi,2);

    // Parallel approach funnels and dashed extensions of the centre line.
    for (int sign : {-1,1}) {
        for (int side : {-1,1})
            strip(62*sign,3*side,245*sign,18*side,rgb(0x507484),1);
        for (int u=66;u<=240;u+=10)
            strip(sign*u,0,sign*(u+5),0,rgb(0x8db0bd),1.1f);
    }
    block(-59,-5,118,10,rgb(0xc6dde1));
    block(-58,-4,116,8,rgb(0x26394b));
    for (int u=-46;u<50;u+=8) strip(u,0,u+4,0,rgb(0xedf9fc),1.1f);
    for (int end : {-1,1}) {
        for (int v=-3;v<=3;v+=2) strip(end*56,v,end*50,v,rgb(0xf1fafb),1);
        for (int v : {-5,5}) {
            auto p=field(end*59,v);
            g.dot(p.x,p.y,1.6f,end<0?rgb(0x5ef6c4):rgb(0xffb671));
        }
    }
}
} // namespace

void drawMap(Canvas& g) {
    g.clip(MapTop,MapBottom);
    g.rect({0,MapTop,Width,MapBottom-MapTop},rgb(0x183447));
    const Point foothills[]={{-3,21},{125,21},{121,43},{92,57},{90,72},{78,80},
        {59,78},{48,91},{45,107},{19,109},{-4,126}};
    g.polygon(foothills,11,rgb(0x1b404c));
    const Point headland[]={{318,10},{480,10},{480,123},{468,120},{452,110},
        {416,107},{412,84},{395,69},{375,68},{363,58},{333,62}};
    g.polygon(headland,11,rgb(0x1c414b));
    // Two neighbourhood grids with low-contrast streets and larger arterial roads.
    for (int i=0;i<65;++i) {
        int x=(i*7)%162, y=70+(i*11)%81;
        g.line(x,y,x+39,y-12,rgb(0x234052),0.8f);
        g.line(x,y,x+7,y+21,rgb(0x234052),0.8f);
        g.line(x+139,y-51,x+178,y-63,rgb(0x244355),0.8f);
        g.line(x+151,y-93,x+158,y-72,rgb(0x244355),0.8f);
    }
    const Point river[]={{69,22},{83,46},{112,63},{135,65},{160,79},{165,104},
        {156,114},{161,133},{154,159},{165,181},{159,192}};
    outline(g,river,rgb(0x295369),7);
    outline(g,river,rgb(0x0c273c),5);
    const Point road[]={{-1,131},{32,118},{70,114},{93,103},{113,103},{136,88},
        {162,86},{178,93},{193,94},{222,84},{258,61},{298,51},{355,52},
        {368,58},{386,56},{429,36},{460,34},{481,44}};
    outline(g,road,rgb(0x395768),2.1f);
    const Point ring[]={{98,20},{103,42},{122,51},{141,55},{152,67},{152,82},
        {142,100},{120,111},{117,129},{122,153},{116,170}};
    outline(g,ring,rgb(0x375361),1.6f);
    const Point bay[]={{-8,146},{21,138},{29,142},{46,137},{59,139},{79,150},
        {83,156},{99,157},{112,165},{119,165},{120,171},{145,172},{151,179},
        {166,180},{179,169},{199,178},{231,165},{253,158},{269,149},{272,139},
        {291,131},{306,129},{318,117},{326,118},{335,129},{352,130},{358,142},
        {366,143},{368,150},{392,145},{395,135},{414,133},{421,116},{437,105},
        {435,97},{422,89},{422,78},{447,77},{469,67},{489,66},{490,230},{-8,230}};
    coast(g,bay);
    const Point island[]={{278,232},{293,204},{318,197},{330,196},{340,185},
        {359,184},{376,172},{392,174},{407,167},{421,178},{430,182},{433,200},
        {419,204},{410,199},{390,212},{381,232}};
    g.polygon(island,16,rgb(0x193b48));
    outline(g,island,rgb(0x325568),1.3f);
    const Point quay[]={{313,216},{329,203},{367,195},{391,184},{416,182}};
    outline(g,quay,rgb(0x315362),1.5f);
    g.line(349,126,357,187,rgb(0x385d6e),2.3f);

    for (int r : {61,122,183}) g.circle(242,121,r,rgb(0x456475),0.75f);
    // The scale and north marker share a clear corner outside the traffic paths.
    const Color scale=rgb(0xb2cddd);
    g.text(27,79,"2 NM",Font::Small,scale);
    g.line(11,84,72,84,scale);
    g.line(11,80,11,84,scale);
    g.line(72,80,72,84,scale);
    airport(g);
    g.text(11,48,"N",Font::Small,rgb(0xa4bdcd));
    const Point north[]={{15,52},{21,68},{15,64},{9,68}};
    g.polygon(north,4,rgb(0xb4cbdc));
    g.line(15,53,15,64,rgb(0x577c98));
    g.clip();
}
} // namespace atc
