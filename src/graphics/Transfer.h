#pragma once
#include "Canvas.h"
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif

namespace atc {
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
extern "C" void atc_pack_pairs(uint16_t* dst,const uint16_t* src,int pairs);
#endif

constexpr bool validTransfer(Box b) {
    return b.x>=0 && b.y>=0 && b.w>0 && b.h>0 && b.h<=Damage::tile &&
           b.w<=Width-b.x && b.h<=Height-b.y;
}

// Copy a tile run from the native framebuffer into a distinct, contiguous
// strip of at least b.w*b.h pixels, in the NV3041A's high-byte-first order.
inline bool packTransfer(Color* strip,const Color* frame,Box b) {
    if (!strip || !frame || !validTransfer(b)) return false;
    const Color* src=frame+b.y*Width+b.x;
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    static_assert(Width%2==0);
    // All tile runs have an even width and word-aligned start on both sides.
    if (!(b.w&1) && !((uintptr_t(src)|uintptr_t(strip))&3u)) {
        if (b.w==Width)
            atc_pack_pairs(strip,src,Width*b.h/2);
        else
            for (int i=0;i<b.h;++i)
                atc_pack_pairs(strip+i*b.w,src+i*Width,b.w/2);
        return true;
    }
#endif
    // Portable path also handles odd sizes and halfword-aligned row starts.
    auto* wire=reinterpret_cast<uint8_t*>(strip);
    for (int i=0;i<b.h;++i) {
        const Color* row=src+i*Width;
        for (int j=0;j<b.w;++j) {
            *wire++=uint8_t(row[j]>>8);
            *wire++=uint8_t(row[j]);
        }
    }
    return true;
}
} // namespace atc
