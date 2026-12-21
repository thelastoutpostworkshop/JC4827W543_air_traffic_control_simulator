#pragma once
#include "Canvas.h"

namespace atc {
enum class TileMode { All, Cpp, Asm };

// The caller owns a separate full-size buffer of native RGB565 pixels.
// Invalidate after any display write that bypasses present(), including
// diagnostics. The next comparison starts with a full-screen transfer.
struct TileHistory {
    Color* pixels=nullptr;
    bool valid=false;
    using Send=void (*)(const Color*,int,int,int,int,bool);

    void invalidate() { valid=false; }
    Damage filter(const Color* frame,const Damage& candidate,TileMode mode) const;
    void remember(const Color* frame,Box sent);
    // The synchronous sender must finish each tile run before returning.
    Damage present(const Color* frame,const Damage& candidate,TileMode mode,bool packed,Send send);
};
} // namespace atc
