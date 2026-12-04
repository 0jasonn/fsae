#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Float (bits in r0) to unsigned 32-bit integer, saturating: negative values give 0 (-0.0 and small negatives) or
// 0xffffffff (NaN), too large values give 0xffffffff. Hand-written assembly.
extern "C" {
asm u32 func_0200dd38(u32 value) {
    nofralloc
    tst r0, #0x80000000
    bne @negative
    mov r1, #0x9e
    subs r1, r1, r0, lsr #0x17
    blt @saturate
    mov r2, r0, lsl #0x8
    orr r0, r2, #0x80000000
    mov r0, r0, lsr r1
    bx lr
@negative:
    mov r2, #0xff000000
    cmp r2, r0, lsl #0x1
    movhs r0, #0x0
    mvnlo r0, #0x0
    bx lr
@saturate:
    mvn r0, #0x0
    bx lr
}
}
