#include "Canvas.h"
#include <algorithm>
#include <cmath>
#include <cstring>

#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif

namespace atc {
using std::min;
using std::max;

namespace {
// Green occupies bits 21..26, leaving room for a five-bit weight per channel.
// Unsigned subtraction wraps when the source is darker than the destination.
[[gnu::always_inline]] inline Color packedBlend(Color dst, Color src, uint32_t weight) {
    constexpr uint32_t mask=0x07e0f81fu;
    const uint32_t d=(uint32_t(dst)*0x10001u)&mask;
    const uint32_t s=(uint32_t(src)*0x10001u)&mask;
    const uint32_t blend=(((s-d)*weight+(d<<5)+0x02008010u)>>5)&mask;
    return Color(blend|(blend>>16));
}

#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
extern "C" void atc_canvas_fill(Color* dst,int width,int rows,uint32_t strideBytes,uint32_t color);
extern "C" uint32_t atc_canvas_glyph_row(Color* dst,const uint8_t* data,uint32_t offset,
                                          int width,uint32_t color);
#else
// Desktop models for the two Xtensa kernels in CanvasKernels.S.
void atc_canvas_fill(Color* dst,int width,int rows,uint32_t strideBytes,uint32_t color) {
    const uint32_t pair=uint32_t(Color(color))*0x10001u;
    for (int j=0;j<rows;++j) {
        Color* row=dst+j*(strideBytes/sizeof(Color));
        int x=0;
        if (width && (uintptr_t(row)&2)) row[x++]=Color(color);
        for (;x+1<width;x+=2) std::memcpy(row+x,&pair,sizeof(pair));
        if (x<width) row[x]=Color(color);
    }
}

uint32_t atc_canvas_glyph_row(Color* dst,const uint8_t* data,uint32_t offset,
                              int width,uint32_t color) {
    uint32_t covered=0;
    for (int i=0;i<width;++i,++offset) {
        const uint8_t pair=data[offset/2];
        const int n=(offset&1)?(pair&15):(pair>>4);
        if (!n) continue;
        covered|=1u<<i;
        dst[i]=n==15?Color(color):packedBlend(dst[i],Color(color),(17*n+4)>>3);
    }
    return covered;
}
#endif
} // namespace

[[gnu::always_inline]] inline void Canvas::plot(int x,int y,Color c,int a,bool packed) {
    if (x < 0 || x >= Width || y < top_ || y >= bottom_ || a <= 0) return;
    if (damage_) damage_->point(x,y);
    Color& d = pixels_[y*Width+x];
    if (a >= 255) { d = c; return; }
    // Five-bit weights leave a gap between blue and red during multiplication.
    int weight = (a+4) >> 3;
    if (packed) { d=packedBlend(d,c,weight); return; }
    uint32_t rb = ((c & 0xf81f) * weight + (d & 0xf81f) * (32-weight) + 0x8010) >> 5;
    uint32_t g = ((c & 0x07e0) * weight + (d & 0x07e0) * (32-weight) + 0x200) >> 5;
    d = (rb & 0xf81f) | (g & 0x07e0);
}

void Canvas::pixel(int x, int y, Color c, int a) {
    plot(x,y,c,a,modes_.graphics);
}

void Canvas::rect(Box b, Color color) {
    int x0 = max(0,b.x), x1 = min(Width,b.x+b.w);
    int y0 = max(top_,b.y), y1 = min(bottom_,b.y+b.h);
    if (x0 >= x1 || y0 >= y1) return;
    if (damage_) damage_->mark(x0,y0,x1,y1);
    if (modes_.graphics) {
        static_assert(Width*sizeof(Color)%4==0);
        atc_canvas_fill(pixels_+y0*Width+x0,x1-x0,y1-y0,Width*sizeof(Color),color);
        return;
    }
    for (int y=y0; y<y1; ++y)
        std::fill_n(pixels_ + y*Width + x0,x1-x0,color);
}

void Canvas::roundRect(Box b, int r, Color color) {
    r = min(r,min(b.w,b.h)/2);
    rect({b.x,b.y+r,b.w,b.h-2*r},color);
    for (int y=0;y<r;++y) {
        float dy = r-y-0.5f;
        float inset = r-sqrtf(r*r-dy*dy);
        int w = int(ceilf(inset));
        for (int row : {b.y+y,b.y+b.h-1-y}) {
            rect({b.x+w,row,b.w-2*w,1},color);
            plot(b.x+w-1,row,color,int((w-inset)*255),modes_.graphics);
            plot(b.x+b.w-w,row,color,int((w-inset)*255),modes_.graphics);
        }
    }
}

// Walk the dominant axis and blend only the two edges of each stroke.
void Canvas::line(float x, float y, float ex, float ey, Color c, float width) {
    bool steep = fabsf(ey-y) > fabsf(ex-x);
    if (steep) { std::swap(x,y); std::swap(ex,ey); }
    if (ex < x) { std::swap(x,ex); std::swap(y,ey); }
    float slope = (ex-x < 0.001f) ? 0.f : (ey-y)/(ex-x);
    float half = 0.5f*width*sqrtf(1+slope*slope);
    int first = max(steep?top_:0,int(roundf(x)));
    int last = min((steep?bottom_:Width)-1,int(roundf(ex)));
    for (int i=first;i<=last;++i) {
        float center = y+(i-x)*slope;
        float lo=center-half, hi=center+half;
        for (int j=int(floorf(lo+0.5f));j<=int(floorf(hi+0.5f));++j) {
            int alpha=int(255*(min(hi,j+0.5f)-max(lo,j-0.5f)));
            plot(steep?j:i,steep?i:j,c,alpha,modes_.graphics);
        }
    }
}

void Canvas::circle(float x, float y, float r, Color c, float width) {
    int steps = max(16,int(4*r));
    Point p{x+r,y};
    for (int i=1;i<=steps;++i) {
        float a = 6.2831853f*i/steps;
        Point q{x+r*cosf(a),y+r*sinf(a)};
        line(p.x,p.y,q.x,q.y,c,width);
        p=q;
    }
}

void Canvas::dot(float x, float y, float r, Color c) {
    for (int j=int(y-r-1);j<=y+r+1;++j)
        for (int i=int(x-r-1);i<=x+r+1;++i) {
            float d = sqrtf((i-x)*(i-x)+(j-y)*(j-y));
            plot(i,j,c,int(255*(r+0.5f-d)),modes_.graphics);
        }
}

void Canvas::polygon(const Point* pts, int n, Color c) {
    if (n<3 || n>64) return;
    float ymin=pts[0].y, ymax=ymin;
    for (int i=1;i<n;++i) {
        ymin=min(ymin,pts[i].y);
        ymax=max(ymax,pts[i].y);
    }
    for (int y=max(top_,int(ceilf(ymin)));y<min(bottom_,int(ceilf(ymax)));++y) {
        float cuts[64];
        int size=0;
        Point a=pts[n-1];
        for (int i=0;i<n;++i) {
            Point b=pts[i];
            if ((a.y>y)!=(b.y>y)) {
                float v=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y);
                int j=size++;
                while (j && cuts[j-1]>v) {cuts[j]=cuts[j-1];--j;}
                cuts[j]=v;
            }
            a=b;
        }
        for (int i=1;i<size;i+=2) {
            int left=int(ceilf(cuts[i-1])), right=int(ceilf(cuts[i]));
            rect({left,y,right-left,1},c);
        }
    }
}

void Canvas::text(int x, int y, const char* s, Font font, Color color) {
    for (;*s;++s) {
        auto g=glyph(font,*s);
        // Current fonts span at most 17 pixels. A row then touches two tiles
        // at most, even when its first pixel falls at the end of a tile.
        if (modes_.text && g.width<=Damage::tile+1) {
            const int left=x+g.left,top=y+g.top;
            const int x0=max(left,0),x1=min(left+g.width,Width);
            const int y0=max(top,top_),y1=min(top+g.height,bottom_);
            if (x0<x1) for (int row=y0;row<y1;++row) {
                // Rows have no padding. A clipped row can start on either nibble.
                const int offset=(row-top)*g.width+(x0-left);
                const uint32_t ink=atc_canvas_glyph_row(pixels_+row*Width+x0,g.data,
                                                         offset,x1-x0,color);
                if (damage_ && ink) {
                    static_assert(Damage::tile==16);
                    const uint32_t covered=ink<<(x0%Damage::tile);
                    const uint32_t tiles=((covered&0xffff)?1u:0u)|((covered>>16)?2u:0u);
                    damage_->bits[row/Damage::tile]|=tiles<<(x0/Damage::tile);
                }
            }
        } else {
            int offset=0;
            for (int j=0;j<g.height;++j)
                for (int i=0;i<g.width;++i,++offset) {
                    uint8_t pair=g.data[offset/2];
                    int nibble=(offset&1)?(pair&15):(pair>>4);
                    if (nibble) plot(x+g.left+i,y+g.top+j,color,nibble*17,false);
                }
        }
        x+=g.advance;
    }
}

// Interpolate 4-bit glyph coverage for titles and the report score.
int Canvas::largeText(int x,int baseline,const char* s,int scale,Color color,int tracking) {
    for (;*s;++s) {
        const Glyph d=glyph(Font::Title,*s);
        auto coverage=[&](int i,int j) {
            if (i<0 || j<0 || i>=d.width || j>=d.height) return 0;
            const int k=j*d.width+i;
            return (d.data[k/2]>>(k%2?0:4))&15;
        };
        for (int j=0;j<=d.height;++j) for (int i=0;i<=d.width;++i) {
            const int a=coverage(i-1,j-1),b=coverage(i,j-1);
            const int c=coverage(i-1,j),e=coverage(i,j);
            if (modes_.text && !(a|b|c|e)) continue;
            for (int v=0;v<scale;++v) for (int u=0;u<scale;++u) {
                const int weight=(a*(scale-u)+b*u)*(scale-v)+(c*(scale-u)+e*u)*v;
                plot(x+(d.left+i)*scale+u-scale+1,baseline+(d.top+j)*scale+v-scale+1,
                     color,36*weight/(scale*scale)-142,modes_.text);
            }
        }
        x+=scale*d.advance+tracking;
    }
    return x;
}

int Canvas::measure(const char* s, Font font) {
    int width=0;
    for (;*s;++s) width+=glyph(font,*s).advance;
    return width;
}
} // namespace atc
