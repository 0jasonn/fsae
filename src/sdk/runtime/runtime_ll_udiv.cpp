#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Unsigned 64-bit division helper with two entry points (quotient / remainder), see runtime_math.h. The zero-divisor
// and small-divisor cases are handled here; everything else branches into the shared long-division loop.
extern "C" {
asm void _ll_udiv(void) {
    nofralloc
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #0x0
    b @join
@remainderEntry:
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #0x1
@join:
    orrs r5, r3, r2
    bne @divisorNonZero
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
@divisorNonZero:
    orrs r5, r1, r3
    bne func_0200d7c4
    mov r1, r2
    bl func_0200db5c
    cmp r4, #0x0
    movne r0, r1
    mov r1, #0x0
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
}
}
