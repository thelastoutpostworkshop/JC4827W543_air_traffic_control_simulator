#include "TileHistory.h"
#include "Transfer.h"
#include <cstring>

namespace atc {
namespace {
static_assert(Damage::tile==16 && sizeof(Color)==2 && Width%2==0);

bool differs(const Color* a,const Color* b) {
    for (int row=0;row<Damage::tile;++row)
        if (std::memcmp(a+row*Width,b+row*Width,Damage::tile*sizeof(Color))) return true;
    return false;
}

#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
extern "C" uint32_t atc_tile_differs(const Color* frame,const Color* history,uint32_t strideBytes);
#else
// Model the assembly's paired pixel loads without aliasing the Color arrays.
uint32_t atc_tile_differs(const Color* a,const Color* b,uint32_t strideBytes) {
    for (int row=0;row<Damage::tile;++row) {
        const int start=row*(strideBytes/sizeof(Color));
        for (int x=0;x<Damage::tile;x+=2) {
            uint32_t left,right;
            std::memcpy(&left,a+start+x,sizeof(left));
            std::memcpy(&right,b+start+x,sizeof(right));
            if (left!=right) return 1;
        }
    }
    return 0;
}
#endif
} // namespace

Damage TileHistory::filter(const Color* frame,const Damage& candidate,TileMode mode) const {
    if (mode==TileMode::All || !pixels || !frame || pixels==frame) return candidate;
    Damage changed;
    if (!valid) {
        changed.mark(0,0,Width,Height);
        return changed;
    }
    // Tile offsets and the stride preserve the base pointers' word alignment.
    const bool paired=mode==TileMode::Asm && !((uintptr_t(frame)|uintptr_t(pixels))&3u);
    candidate.visit([&](Box b) {
        for (int x=b.x;x<b.x+b.w;x+=Damage::tile) {
            const int at=b.y*Width+x;
            if (paired ? atc_tile_differs(frame+at,pixels+at,Width*sizeof(Color))
                       : differs(frame+at,pixels+at))
                changed.point(x,b.y);
        }
    });
    return changed;
}

void TileHistory::remember(const Color* frame,Box sent) {
    if (!pixels || !frame || pixels==frame || !validTransfer(sent)) return;
    const int start=sent.y*Width+sent.x;
    if (sent.w==Width) {
        std::memcpy(pixels+start,frame+start,sent.h*Width*sizeof(Color));
        return;
    }
    for (int row=0;row<sent.h;++row) {
        const int at=start+row*Width;
        std::memcpy(pixels+at,frame+at,sent.w*sizeof(Color));
    }
}

Damage TileHistory::present(const Color* frame,const Damage& candidate,TileMode mode,bool packed,Send send) {
    if (!frame || !send) {
        invalidate();
        return {};
    }
    const bool comparing=mode!=TileMode::All && pixels && pixels!=frame;
    const Damage sent=filter(frame,candidate,mode);
    sent.visit([&](Box b) {
        send(frame,b.x,b.y,b.w,b.h,packed);
        if (comparing) remember(frame,b);
    });
    valid=comparing;
    return sent;
}
} // namespace atc
