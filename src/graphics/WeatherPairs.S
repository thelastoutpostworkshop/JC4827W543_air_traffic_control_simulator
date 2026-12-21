// ESP32-S3, Xtensa windowed ABI. The caller passes whole pairs starting
// on an even storm-grid coordinate. Each source row has pairs+1 bytes.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
// a11 = intensity + growth - 18. Transparent pixels skip the store in
// overlay mode, or copy the source pixel verbatim in restore mode.
// For 0..250, (n*137)>>11 is exactly n/15. Each band holds two words:
// inverse alpha and the preweighted, rounded RGB565 contribution.
    .macro blend_pixel offset, restore
    .if \restore
    l16ui   a12, a5, \offset
    .endif
    bltz    a11, .Lskip\@
    movi    a13, 137
    mull    a11, a11, a13
    movi.n  a13, 11
    srli    a11, a11, 11
    min     a11, a11, a13
    addx8   a11, a11, a7
    .if !\restore
    l16ui   a12, a2, \offset
    .endif
    l32i.n  a13, a11, 0
    l32i.n  a14, a11, 4
    slli    a15, a12, 16
    or      a12, a12, a15
    and     a12, a12, a8
    mull    a12, a12, a13
    add.n   a12, a12, a14
    srli    a12, a12, 5
    and     a12, a12, a8
    extui   a15, a12, 16, 16
    or      a12, a12, a15
    .if \restore
.Lskip\@:
    .endif
    s16i    a12, a2, \offset
    .if !\restore
.Lskip\@:
    .endif
    .endm

// a2 = destination, a3/a4 = grid rows, a7 = packed bands.
// Overlay uses a5 = pair count, a6 = signed bias (growth - 18).
// Restore uses a5 = static map, a6 = signed bias in the high halfword
// and pair count in the low halfword to stay within six ABI registers.
    .macro weather_loop name, restore
    .section .text.\name,"ax",@progbits
    .align 4
    .global \name
    .type \name,@function
\name:
    entry   a1, 32
    movi    a8, 0x07e0f81f
    l8ui    a9, a3, 0
    l8ui    a10, a4, 0
    add.n   a9, a9, a10
    .if \restore
    extui   a10, a6, 0, 16
    srai    a6, a6, 16
    loopnez a10, .Ldone\@
    .else
    loopnez a5, .Ldone\@
    .endif
    l8ui    a10, a3, 1
    l8ui    a12, a4, 1
    srli    a11, a9, 1
    add.n   a10, a10, a12
    add.n   a11, a11, a6
    blend_pixel 0, \restore
    add.n   a11, a9, a10
    srli    a11, a11, 2
    add.n   a11, a11, a6
    blend_pixel 2, \restore
    mov.n   a9, a10
    addi.n  a3, a3, 1
    addi.n  a4, a4, 1
    addi.n  a2, a2, 4
    .if \restore
    addi.n  a5, a5, 4
    .endif
.Ldone\@:
    retw.n
    .size \name, .-\name
    .endm

    weather_loop atc_weather_pairs, 0
    weather_loop atc_restore_pairs, 1
#endif
