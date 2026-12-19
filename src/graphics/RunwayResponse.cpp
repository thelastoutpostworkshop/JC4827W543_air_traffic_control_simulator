#include "RunwayResponse.h"
#include <algorithm>
#include <cstdlib>
#include <initializer_list>

namespace atc {
namespace {
constexpr Color dark=rgb(0x071320),yellow=rgb(0xffdb46),white=rgb(0xfaffff);

// Work in pixels along and across runway 07, matching the airport map.
Point field(float u,float v) {
    return {242+0.9135f*u+0.4067f*v,121-0.4067f*u+0.9135f*v};
}

void closure(Canvas& g) {
    // Dim the surface without hiding the weather. For the 9:-4 heading
    // these integer projections are in units of sqrt(97) per pixel.
    for (int x=-57;x<=57;++x) {
        const int mid=-4*x/9;
        for (int y=mid-7;y<=mid+7;++y) {
            if (std::abs(9*x-4*y)<=580 && std::abs(4*x+9*y)<=60)
                g.pixel(242+x,121+y,rgb(0x150c22),202);
        }
    }
    for (int side:{-1,1}) {
        const auto start=field(-59,6*side),end=field(59,6*side);
        g.line(start.x,start.y,end.x,end.y,dark,4.2f);
        g.line(start.x,start.y,end.x,end.y,rgb(0xff5457),1.8f);
        for (int i=-45;i<=45;i+=15) {
            const auto lamp=field(i,6*side);
            g.dot(lamp.x,lamp.y,1.4f,rgb(0xffaa63));
        }
        // Mark each closed threshold even if a label covers the other end.
        const float u=55*side;
        for (Color ink:{dark,yellow}) for (int sign:{-1,1}) {
            const auto a=field(u-4,-4*sign),b=field(u+4,4*sign);
            g.line(a.x,a.y,b.x,b.y,ink,ink==dark?4.6f:2.3f);
        }
    }
}

void truck(Canvas& g,uint32_t ms) {
    // Accelerate for one second, cruise, then brake before the far X.
    const float t=std::min(12.f,ms*0.001f);
    const float distance=t<1?t*t/2:t>11?11-(12-t)*(12-t)/2:t-0.5f;
    const float u=-36+72*distance/11;
    auto stripe=[&](float from,float to,float v,Color ink,float width) {
        const auto a=field(u+from,v),b=field(u+to,v);
        g.line(a.x,a.y,b.x,b.y,ink,width);
    };
    stripe(-11,11,0,dark,12);
    stripe(-10,10,0,rgb(0xf44534),9.5f);
    stripe(-9,-2,0,rgb(0x883129),4);
    stripe(-9,-2,0,rgb(0xd5e1e7),2);
    stripe(0,9,0,white,8);
    stripe(4,8,0,rgb(0x13384e),6);
    stripe(8,10,0,rgb(0xff5338),4);
    const int flash=(ms/320)%2?1:-1;
    for (int side:{-1,1}) {
        for (int wheel:{-7,7}) stripe(wheel-2,wheel+2,5.5f*side,dark,2.5f);
        stripe(-9,-1,3.4f*side,yellow,1.2f);
        const auto lamp=field(u+2,3*side);
        const Color lens=side>0?rgb(0x14beff):rgb(0xff2753);
        g.dot(lamp.x,lamp.y,3.f,dark);
        g.dot(lamp.x,lamp.y,side==flash?3.f:1.6f,lens);
        if (side==flash) g.dot(lamp.x,lamp.y,1.4f,white);
        const auto head=field(u+10,3.2f*side);
        g.dot(head.x,head.y,1,white);
    }
}
} // namespace

void runwayResponse(Canvas& g,uint32_t sinceClosure) {
    closure(g);
    truck(g,sinceClosure);
}
} // namespace atc
