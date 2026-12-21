// ESP32-S3, Xtensa windowed ABI. a2 = aligned output, a3 = aligned input,
// a4 = number of 32-bit words. Swap bytes within each pixel, keeping the
// left and right RGB565 pixels in their original order.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif
#if defined(__XTENSA__) && defined(CONFIG_IDF_TARGET_ESP32S3)
    .section .text.atc_pack_pairs,"ax",@progbits
    .align 4
    .global atc_pack_pairs
    .type atc_pack_pairs,@function
atc_pack_pairs:
    entry   a1, 32
    movi    a5, 0x00ff00ff
    loopnez a4, .Ldone
    l32i.n  a6, a3, 0
    addi.n  a3, a3, 4
    and     a7, a6, a5
    srli    a6, a6, 8
    and     a6, a6, a5
    slli    a7, a7, 8
    or      a6, a6, a7
    s32i.n  a6, a2, 0
    addi.n  a2, a2, 4
.Ldone:
    retw.n
    .size atc_pack_pairs, .-atc_pack_pairs
#endif
