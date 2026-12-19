#pragma once

#include <stdint.h>

namespace atc {

struct Glyph {
    // Row-major 4-bit opacity, high nibble first, no padding between rows.
    // An empty glyph has null data and still advances the pen.
    const uint8_t* data;
    int width, height;
    int left, top;  // Signed offsets from the pen at the baseline.
    int advance;
};

enum class Font { Small, Body, Bold, Title };

// Printable ASCII only. Other input maps to '?'.
Glyph glyph(Font font, char ch);

}  // namespace atc
