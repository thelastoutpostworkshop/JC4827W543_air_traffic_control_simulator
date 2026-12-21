// ESP32-S3, Xtensa windowed ABI. The caller passes whole pairs starting
// on an even storm-grid coordinate. Each source row has pairs+1 bytes.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    .section .text.atc_weather_pairs,"ax",@progbits
    .align 4
    .global atc_weather_pairs
    .type atc_weather_pairs,@function

// a11 = intensity + growth - 18. Negative values leave the map untouched.
// For 0..250, (n*137)>>11 is exactly n/15. Each band holds two words:
// inverse alpha and the preweighted, rounded RGB565 contribution.
    .macro blend_pixel offset
    bltz    a11, .Lskip\@
    movi    a12, 137
    mull    a11, a11, a12
    movi.n  a12, 11
    srli    a11, a11, 11
    min     a11, a11, a12
    addx8   a11, a11, a7
    l16ui   a12, a2, \offset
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
    s16i    a12, a2, \offset
.Lskip\@:
    .endm

// a2 = destination, a3/a4 = grid rows, a5 = pair count,
// a6 = growth - 18, a7 = packed bands. Keep adjacent column sums in a9/a10.
atc_weather_pairs:
    entry   a1, 32
    movi    a8, 0x07e0f81f
    l8ui    a9, a3, 0
    l8ui    a10, a4, 0
    add.n   a9, a9, a10
    loopnez a5, .Ldone
    l8ui    a10, a3, 1
    l8ui    a12, a4, 1
    srli    a11, a9, 1
    add.n   a10, a10, a12
    add.n   a11, a11, a6
    blend_pixel 0
    add.n   a11, a9, a10
    srli    a11, a11, 2
    add.n   a11, a11, a6
    blend_pixel 2
    mov.n   a9, a10
    addi.n  a3, a3, 1
    addi.n  a4, a4, 1
    addi.n  a2, a2, 4
.Ldone:
    retw.n
    .size atc_weather_pairs, .-atc_weather_pairs
#endif
