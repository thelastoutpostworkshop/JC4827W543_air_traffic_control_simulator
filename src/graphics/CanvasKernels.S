// ESP32-S3 Xtensa windowed ABI. Canvas clips both operations before entry.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    .section .text.atc_canvas_fill,"ax",@progbits
    .align 4
    .global atc_canvas_fill
    .type atc_canvas_fill,@function

// a2 destination, a3 width, a4 rows, a5 byte stride, a6 RGB565.
// The stride is a multiple of four, so the first pixel has the same
// alignment on every row. Peel a halfword if needed before paired stores.
atc_canvas_fill:
    entry   a1, 32
    beqz    a3, .LfillDone
    beqz    a4, .LfillDone
    extui   a7, a2, 1, 1
    sub     a3, a3, a7
    srli    a8, a3, 3
    extui   a6, a6, 0, 16
    slli    a9, a6, 16
    or      a9, a9, a6
.Lrow:
    mov.n   a10, a2
    beqz    a7, .Laligned
    s16i    a6, a10, 0
    addi.n  a10, a10, 2
.Laligned:
    loopnez a8, .Ltail
    s32i.n  a9, a10, 0
    s32i.n  a9, a10, 4
    s32i.n  a9, a10, 8
    s32i.n  a9, a10, 12
    addi    a10, a10, 16
.Ltail:
    bbci    a3, 2, .Ltwo
    s32i.n  a9, a10, 0
    s32i.n  a9, a10, 4
    addi.n  a10, a10, 8
.Ltwo:
    bbci    a3, 1, .Lone
    s32i.n  a9, a10, 0
    addi.n  a10, a10, 4
.Lone:
    bbci    a3, 0, .LnextRow
    s16i    a6, a10, 0
.LnextRow:
    add.n   a2, a2, a5
    addi.n  a4, a4, -1
    bnez    a4, .Lrow
.LfillDone:
    retw.n
    .size atc_canvas_fill, .-atc_canvas_fill

    .section .text.atc_canvas_glyph_row,"ax",@progbits
    .align 4
    .global atc_canvas_glyph_row
    .type atc_canvas_glyph_row,@function

// a2 destination, a3 glyph bytes, a4 starting nibble, a5 width, a6 RGB565.
// Return bit i for each nontransparent pixel at destination[i].
atc_canvas_glyph_row:
    entry   a1, 32
    movi    a8, 0x07e0f81f
    movi    a9, 0x02008010
    slli    a7, a6, 16
    or      a7, a7, a6
    and     a7, a7, a8
    movi.n  a10, 0
    movi.n  a11, 1
    loopnez a5, .LglyphDone
    srli    a12, a4, 1
    add.n   a12, a12, a3
    l8ui    a12, a12, 0
    bbsi    a4, 0, .Llow
    srli    a12, a12, 4
.Llow:
    extui   a12, a12, 0, 4
    beqz    a12, .LnextPixel
    or      a10, a10, a11
    // Weight = (17 * coverage + 4) >> 3. Avoid a PSRAM read at full coverage.
    slli    a13, a12, 4
    add.n   a12, a12, a13
    addi.n  a12, a12, 4
    srli    a12, a12, 3
    mov.n   a13, a6
    beqi    a12, 32, .Lstore
    // Packed red, green and blue interpolation mirrors packedBlend().
    l16ui   a14, a2, 0
    slli    a15, a14, 16
    or      a14, a14, a15
    and     a14, a14, a8
    sub     a13, a7, a14
    mull    a13, a13, a12
    slli    a14, a14, 5
    add.n   a13, a13, a14
    add.n   a13, a13, a9
    srli    a13, a13, 5
    and     a13, a13, a8
    extui   a15, a13, 16, 16
    or      a13, a13, a15
.Lstore:
    s16i    a13, a2, 0
.LnextPixel:
    addi.n  a4, a4, 1
    add.n   a11, a11, a11
    addi.n  a2, a2, 2
.LglyphDone:
    mov.n   a2, a10
    retw.n
    .size atc_canvas_glyph_row, .-atc_canvas_glyph_row
#endif
