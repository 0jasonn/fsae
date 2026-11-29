#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Double to unsigned 64-bit conversion (see runtime_math.h): the exponent is rebased to 1023 + 63, the 53-bit mantissa
// is shifted right by the difference, and out-of-range inputs saturate.
extern "C" {
asm void func_0200dd78(void) {
    nofralloc
    tst r1, #0x80000000
    bne @negative
    ldr r2, =0x43e
    subs r2, r2, r1, lsr #0x14
    blt @saturate
    cmp r2, #0x40
    bge @zero
    mov ip, r1, lsl #0xb
    orr ip, ip, #0x80000000
    orr ip, ip, r0, lsr #0x15
    cmp r2, #0x20
    ble @small
    sub r2, r2, #0x20
    mov r1, #0x0
    mov r0, ip, lsr r2
    bx lr
@small:
    mov r3, r0, lsl #0xb
    mov r1, ip, lsr r2
    mov r0, r3, lsr r2
    rsb r2, r2, #0x20
    orr r0, r0, ip, lsl r2
    bx lr
@zero:
    mov r1, #0x0
    mov r0, #0x0
    bx lr
@negative:
    cmn r1, #0x100000
    cmpeq r0, #0x0
    bhi @saturate
    mov r1, #0x0
    mov r0, #0x0
    bx lr
@saturate:
    mvn r1, #0x0
    mvn r0, #0x0
    bx lr
}
}
