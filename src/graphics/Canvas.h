#pragma once
#include <stdint.h>
#include "Fonts.h"

namespace atc {
constexpr int Width = 480, Height = 272;
constexpr int MapTop = 30, MapBottom = 220;
using Color = uint16_t;
constexpr Color rgb(uint32_t c) {
    return ((c & 0xf80000) >> 8) | ((c & 0xfc00) >> 5) | ((c & 0xf8) >> 3);
}
struct Point { float x, y; };
struct Box {
    int x, y, w, h;
    bool contains(int px, int py, int margin = 0) const {
        return px >= x-margin && px < x+w+margin && py >= y-margin && py < y+h+margin;
    }
};

// One bit per 16 x 16 tile. Joined horizontal runs keep QSPI setup overhead low.
struct Damage {
    static constexpr int tile=16, cols=Width/tile, bands=Height/tile;
    static_assert(cols<32 && Width%tile==0 && Height%tile==0,"Tile layout");
    uint32_t bits[bands]={};
    unsigned count() const {
        unsigned total=0;
        for (uint32_t row:bits) total+=__builtin_popcount(row);
        return total;
    }
    void point(int x,int y) { bits[y/tile] |= 1u << (x/tile); }
    // The caller supplies clipped, non-empty bounds.
    void mark(int x0,int y0,int x1,int y1) {
        uint32_t mask=(1u<<((x1-1)/tile+1))-(1u<<(x0/tile));
        for (int i=y0/tile;i<=(y1-1)/tile;++i) bits[i]|=mask;
    }
    template<class F> void visit(F run) const {
        for (int row=0;row<bands;++row) {
            uint32_t line=bits[row];
            for (int i=0;i<cols;) {
                if (!(line & (1u<<i))) {++i;continue;}
                int left=i++;
                while (i<cols && (line & (1u<<i))) ++i;
                run(Box{left*tile,row*tile,(i-left)*tile,tile});
            }
        }
    }
};

struct CanvasModes { bool graphics=false, text=false; };

// All rectangles use an exclusive far edge. Drawing always clips to the panel.
class Canvas {
public:
    explicit Canvas(Color* pixels, Damage* damage=nullptr, CanvasModes modes={})
        : pixels_(pixels),damage_(damage),modes_(modes) {}
    void clip(int top = 0, int bottom = Height) { top_ = top; bottom_ = bottom; }
    void pixel(int x, int y, Color color, int alpha = 255);
    void rect(Box bounds, Color color);
    void roundRect(Box bounds, int radius, Color color);
    void line(float x, float y, float ex, float ey, Color color, float width = 1);
    void circle(float x, float y, float radius, Color color, float width = 1);
    void dot(float x, float y, float radius, Color color);
    void polygon(const Point* pts, int count, Color color);
    void text(int x, int baseline, const char* s, Font font, Color color);
    int largeText(int x,int baseline,const char* s,int scale,Color color,int tracking=0);
    static int measure(const char* s, Font font);
private:
    void plot(int x,int y,Color color,int alpha,bool packed);
    Color* pixels_;
    Damage* damage_;
    CanvasModes modes_;
    int top_ = 0, bottom_ = Height;
};
} // namespace atc
