#include "sdk/init/init_startup.h"

// Start-up helpers of the ARM9 image (crt0 support), hand-written assembly. Entry copies both blocks to ITCM and calls
// them there, so they must not refer to anything outside themselves.

// Handshake with the other processor: counts the halfword at r0 up until the halfword at r1 changes, then once more.
asm void INITi_SyncWithArm7(void) {
    nofralloc
    ldrh r2, [r1, #0x0]
    ldrh r3, [r0, #0x0]
L_02005010:
    add r3, r3, #0x1
    strh r3, [r0, #0x0]
    ldrh r12, [r1, #0x0]
    cmp r2, r12
    beq L_02005010
    add r3, r3, #0x1
    strh r3, [r0, #0x0]
    bx lr
}

// Clears (r0 = 0) or sets bit 0 of the clock register 0x04004004 and returns the old bit. When the bit changes, waits
// until r1, lowered by 4 per iteration, is negative.
asm void INITi_ChangeCpuClock(void) {
    nofralloc
    cmp r0, #0x0
    ldr r3, =0x4004004
    ldrh r0, [r3, #0x0]
    biceq r2, r0, #0x1
    orrne r2, r0, #0x1
    cmp r0, r2
    and r0, r0, #0x1
    bxeq lr
    strh r2, [r3, #0x0]
L_02005054:
    subs r1, r1, #0x4
    bge L_02005054
    bx lr
}
