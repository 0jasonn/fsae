#include "sdk/init/init_startup.h"

// Start-up helpers of the ARM9 image (crt0 support), mostly hand-written assembly.

// Tail-jumps to the halt loop (INITi_HaltLoop).
asm void INITi_JumpToHaltLoop(void) {
    nofralloc
    ldr ip, =INITi_HaltLoop
    bx ip
}

extern "C" {
// Fills the words from dst (r1) up to dst + size (r2) with value (r0).
asm void INITi_CpuClear32(void) {
    nofralloc
    add ip, r1, r2
L_02004a38:
    cmp r1, ip
    strlt r0, [r1], #0x4
    blt L_02004a38
    bx lr
}

// Cleans the data cache if it is enabled, sets the control-register bits, the ITCM/DTCM region setup and enables them.
asm void INITi_InitCoprocessor(void) {
    nofralloc
    mrc p15, 0x0, r0, c1, c0, 0x0
    tst r0, #0x1
    beq L_02004a88
    tst r0, #0x4
    beq L_02004a80
    mov r1, #0x0
L_02004a60:
    mov r2, #0x0
L_02004a64:
    orr r3, r1, r2
    mcr p15, 0x0, r3, c7, c10, 0x2
    add r2, r2, #0x20
    cmp r2, #0x400
    blt L_02004a64
    adds r1, r1, #0x40000000
    bne L_02004a60
L_02004a80:
    mov r1, #0x0
    mcr p15, 0x0, r1, c7, c10, 0x4
L_02004a88:
    ldr r1, =0xf9005
    bic r0, r0, r1
    ldr r1, =0x2078
    orr r0, r0, r1
    mcr p15, 0x0, r0, c1, c0, 0x0
    mov r1, #0x20
    mcr p15, 0x0, r1, c9, c1, 0x1
    ldr r1, =data_02fe0000
    orr r1, r1, #0xa
    mcr p15, 0x0, r1, c9, c1, 0x0
    mov r1, #0x50000
    orr r0, r0, r1
    mcr p15, 0x0, r0, c1, c0, 0x0
    bx lr
}

}
