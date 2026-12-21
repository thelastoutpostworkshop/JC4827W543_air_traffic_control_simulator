#include "../src/graphics/TileHistory.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace atc;
namespace {
constexpr int count=Width*Height;
using Pixels=std::vector<Color>;

bool same(const Damage& a,const Damage& b) {
    return std::memcmp(a.bits,b.bits,sizeof(a.bits))==0;
}

void compareTiles(int frameOffset,int historyOffset) {
    Pixels image(count+2,0x1234),saved=image;
    Color* frame=image.data()+frameOffset;
    TileHistory history{saved.data()+historyOffset};
    Damage all,one;
    all.mark(0,0,Width,Height);
    one.point(0,0);
    assert(all.count()==Damage::bands*Damage::cols && one.count()==1);
    for (auto mode:{TileMode::Cpp,TileMode::Asm}) {
        history.invalidate();
        assert(same(history.filter(frame,one,mode),all));
        history.valid=true;
        assert(!history.filter(frame,all,mode).count());
        // A single flipped bit at every position in the last tile, including
        // the last halfword of the framebuffer. Exercise both halves of words.
        Damage last;
        last.point(Width-1,Height-1);
        for (int y=Height-16;y<Height;++y) for (int x=Width-16;x<Width;++x) {
            Color& c=frame[y*Width+x];
            c^=Color(1u<<(x%16));
            assert(same(history.filter(frame,last,mode),last));
            assert(!history.filter(frame,one,mode).count());
            c=0x1234;
        }
        for (int x:{0,15,16,Width-1}) for (int y:{0,15,16,Height-1}) {
            Damage expected;
            expected.point(x,y);
            frame[y*Width+x]=0x1235;
            assert(same(history.filter(frame,all,mode),expected));
            frame[y*Width+x]=0x1234;
        }
        assert(image==saved);
    }
}

void presentTiles() {
    Pixels frame(count,0x4827),saved(count,0);
    TileHistory history{saved.data()};
    static Pixels panel(count);
    static Damage received;
    static bool expectedPacked;
    static int runs;
    auto send=[](const Color* src,int x,int y,int w,int h,bool packed) {
        assert(packed==expectedPacked && h==16 && w>0 && !(x%16 || y%16 || w%16));
        ++runs;
        received.mark(x,y,x+w,y+h);
        for (int row=y;row<y+h;++row)
            std::memcpy(panel.data()+row*Width+x,src+row*Width+x,w*sizeof(Color));
    };
    auto check=[&](Damage candidate,TileMode mode,bool packed,Damage expected) {
        runs=0;
        received={};
        expectedPacked=packed;
        const Damage sent=history.present(frame.data(),candidate,mode,packed,send);
        assert(same(sent,received) && same(sent,expected) && panel==frame);
        if (history.valid) assert(saved==frame);
    };
    Damage all;
    all.mark(0,0,Width,Height);
    check({},TileMode::Asm,true,all);
    assert(runs==Damage::bands && history.valid);
    check(all,TileMode::Cpp,false,{});
    assert(!runs);

    // Remove the unchanged middle tile, but keep the two adjacent changes joined.
    Damage first;
    for (int x:{0,31,48}) {
        frame[x]^=0x80;
        first.point(x,0);
    }
    check(all,TileMode::Asm,true,first);
    assert(runs==2);
    check(first,TileMode::All,true,first);
    assert(!history.valid);
    check(first,TileMode::Cpp,false,all);
    panel.back()^=1; // An out-of-band write, such as the diagnostics panel.
    history.invalidate();
    check(first,TileMode::Asm,true,all);
    assert(history.valid);

    // Compare against independent pixel-by-pixel differences over sparse updates.
    uint32_t seed=4827;
    auto random=[&](){ seed=seed*1664525u+1013904223u; return seed>>8; };
    for (int i=0;i<120;++i) {
        Damage candidate,expected;
        for (int k=0;k<200;++k) {
            int x=random()%Width,y=random()%Height;
            candidate.point(x,y);
            if (random()%3==0) frame[y*Width+x]^=Color(random());
        }
        for (int p=0;p<count;++p)
            if (frame[p]!=panel[p]) expected.point(p%Width,p/Width);
        assert(same(history.filter(frame.data(),candidate,TileMode::Cpp),expected));
        assert(same(history.filter(frame.data(),candidate,TileMode::Asm),expected));
        assert(saved==panel); // Filtering alone never commits a change.
        check(candidate,i%2?TileMode::Cpp:TileMode::Asm,i%3==0,expected);
    }
    history.pixels=nullptr;
    frame.front()^=1;
    check(first,TileMode::Asm,true,first);
    assert(!history.valid);
}
} // namespace

void testTiles() {
    compareTiles(0,0);
    compareTiles(1,0);
    compareTiles(0,1);
    presentTiles();
    fprintf(stderr,"Passed tile filtering, history reseeding and partial display reconstruction.\n");
}
