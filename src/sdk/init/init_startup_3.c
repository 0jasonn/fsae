#include "sdk/init/init_startup.h"
#include "sdk/os/os_irq_state.h"

// Start-up helpers of the ARM9 image (crt0 support), mostly hand-written assembly.

// Returns 1 when the console runs in DSi mode (bits 0-1 of the byte at 0x04004000 equal 1).
u32 INITi_IsRunOnTwl(void) {
    return (*(volatile u8 *)0x4004000 & 3) == 1;
}

// Copies size bytes (r2, a multiple of 4) from src (r1) to dst (r0), 32 bytes per iteration.
asm void INITi_Copy32(void) {
    nofralloc
    stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11}
    bics r3, r2, #0x1f
    beq L_02004f28
    add r3, r0, r3
L_02004f18:
    ldmia r1!, {r4, r5, r6, r7, r8, r9, r10, r11}
    stmia r0!, {r4, r5, r6, r7, r8, r9, r10, r11}
    cmp r3, r0
    bgt L_02004f18
L_02004f28:
    tst r2, #0x10
    ldmneia r1!, {r4, r5, r6, r7}
    stmneia r0!, {r4, r5, r6, r7}
    tst r2, #0x8
    ldmneia r1!, {r4, r5}
    stmneia r0!, {r4, r5}
    tst r2, #0x4
    ldmneia r1!, {r4}
    stmneia r0!, {r4}
    ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11}
    bx lr
}

// Fills size bytes (r2) at dst (r0) with the word in r1, 32 bytes per iteration.
asm void INITi_Fill32(void) {
    nofralloc
    stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11}
    mov r4, r1
    mov r5, r1
    mov r6, r1
    mov r7, r1
    mov r8, r1
    mov r9, r1
    mov r10, r1
    mov r11, r1
    bics r3, r2, #0x1f
    beq L_02004f90
    add r3, r0, r3
L_02004f84:
    stmia r0!, {r4, r5, r6, r7, r8, r9, r10, r11}
    cmp r3, r0
    bgt L_02004f84
L_02004f90:
    tst r2, #0x10
    stmneia r0!, {r4, r5, r6, r7}
    tst r2, #0x8
    stmneia r0!, {r4, r5}
    tst r2, #0x4
    stmneia r0!, {r4}
    ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11}
    bx lr
}

