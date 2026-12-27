// OS_GetLockID (0x020173dc) and OS_ReleaseLockID (0x02017434): hand out and return the lock IDs 0x40-0x7f kept as
// bitmaps at 0x02ffffb0. Both are hand-written assembly in the original: the ROM loads the error value -3 with
// `ldr r0, =-3` from a literal pool (mwcc always encodes -3 as mvn) and OS_GetLockID is a leaf around clz.
#include "sdk/os/os_lock.h"

// Takes a free lock ID (0x40 to 0x7f) and returns it, or -3 if none is left.
asm s32 OS_GetLockID(void) {
    ldr r3, =0x2ffffb0
    ldr r1, [r3]
    clz r2, r1
    cmp r2, #0x20
    movne r0, #0x40
    bne L_found
    add r3, r3, #4
    ldr r1, [r3]
    clz r2, r1
    cmp r2, #0x20
    ldr r0, =0xfffffffd
    bxeq lr
    mov r0, #0x60
L_found:
    add r0, r0, r2
    mov r1, #0x80000000
    mov r1, r1, lsr r2
    ldr r2, [r3]
    bic r2, r2, r1
    str r2, [r3]
    bx lr
}

// Returns a lock ID to the free set.
asm void OS_ReleaseLockID(u16 lockId) {
    ldr r3, =0x2ffffb0
    cmp r0, #0x60
    addpl r3, r3, #4
    subpl r0, r0, #0x60
    submi r0, r0, #0x40
    mov r1, #0x80000000
    mov r1, r1, lsr r0
    ldr r2, [r3]
    orr r2, r2, r1
    str r2, [r3]
    bx lr
}
