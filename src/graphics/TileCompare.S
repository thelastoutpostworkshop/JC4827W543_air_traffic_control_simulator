// ESP32-S3 Xtensa windowed ABI. Compare one 16 x 16 RGB565 tile.
// a2/a3 point to word-aligned tile origins, a4 is the common byte stride.
// Return 1 on the first differing word, 0 if all 256 pixels are equal.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    .section .text.atc_tile_differs,"ax",@progbits
    .align 4
    .global atc_tile_differs
    .type atc_tile_differs,@function

// Load two pairs before comparing to avoid an immediate load-to-branch stall.
    .macro compare_four_pixels first,second
    l32i.n  a6, a2, \first
    l32i.n  a7, a3, \first
    l32i.n  a8, a2, \second
    l32i.n  a9, a3, \second
    bne     a6, a7, .Ldifferent
    bne     a8, a9, .Ldifferent
    .endm

atc_tile_differs:
    entry   a1, 32
    movi.n  a5, 16
    loop    a5, .Lequal
    compare_four_pixels 0, 4
    compare_four_pixels 8, 12
    compare_four_pixels 16, 20
    compare_four_pixels 24, 28
    add.n   a2, a2, a4
    add.n   a3, a3, a4
.Lequal:
    movi.n  a2, 0
    retw.n
.Ldifferent:
    movi.n  a2, 1
    retw.n
    .size atc_tile_differs, .-atc_tile_differs
#endif
