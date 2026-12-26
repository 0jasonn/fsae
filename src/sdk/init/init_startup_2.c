#include "sdk/init/init_startup.h"
#include "sdk/os/os_irq_state.h"

// Start-up helpers of the ARM9 image (crt0 support), mostly hand-written assembly.

// Appends the zero-terminated static-initializer list at r0 to the list kept near the end of the shared main-memory area.
asm void INITi_ShelterStaticInitializer(void) {
    nofralloc
    cmp r0, #0x0
    bxeq lr
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    add r1, r1, #0x4000
    sub r1, r1, #0x40
    sub r1, r1, #0x40
    ldr r2, =0x400
    sub r1, r1, r2
    add r1, r1, #0x4
L_02004da8:
    ldr r2, [r1, #0x0]
    cmp r2, #0x0
    addne r1, r1, #0x4
    bne L_02004da8
L_02004db8:
    ldr r2, [r0], #0x4
    str r2, [r1], #0x4
    cmp r2, #0x0
    bne L_02004db8
    bx lr
}

// Calls every function of the sheltered static-initializer list in turn, clearing each entry after the call.
asm void INITi_CallStaticInitializers(void) {
    nofralloc
    stmdb sp!, {lr}
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    add r1, r1, #0x4000
    sub r1, r1, #0x40
    sub r1, r1, #0x40
    ldr r2, =0x400
    sub r1, r1, r2
    add r1, r1, #0x4
L_02004df4:
    ldr r0, [r1, #0x0]
    cmp r0, #0x0
    beq L_02004e18
    stmdb sp!, {r1}
    blx r0
    ldmia sp!, {r1}
    mov r0, #0x0
    str r0, [r1], #0x4
    b L_02004df4
L_02004e18:
    ldmia sp!, {lr}
    bx lr
}

// Expands a backward-compressed (BLZ) image whose end is at r0 in place, then flushes the data cache over it.
asm void INITi_UncompressBackward(void) {
    nofralloc
    cmp r0, #0x0
    beq L_02004ed8
    stmdb sp!, {r4, r5, r6, r7, r8}
    ldmdb r0, {r1, r2}
    add r2, r0, r2
    sub r3, r0, r1, lsr #0x18
    bic r1, r1, #0xff000000
    sub r1, r0, r1
    mov r4, r2
L_02004e4c:
    cmp r3, r1
    ble L_02004eb4
    ldrb r5, [r3, #-0x1]!
    mov r6, #0x8
L_02004e5c:
    subs r6, r6, #0x1
    blt L_02004e4c
    tst r5, #0x80
    bne L_02004e7c
    ldrb r0, [r3, #-0x1]!
    ldrb r8, [r2, #-0x1]
    strb r0, [r2, #-0x1]!
    b L_02004ea8
L_02004e7c:
    ldrb ip, [r3, #-0x1]!
    ldrb r7, [r3, #-0x1]!
    orr r7, r7, ip, lsl #0x8
    bic r7, r7, #0xf000
    add r7, r7, #0x2
    add ip, ip, #0x20
L_02004e94:
    ldrb r0, [r2, r7]
    ldrb r8, [r2, #-0x1]
    strb r0, [r2, #-0x1]!
    subs ip, ip, #0x10
    bge L_02004e94
L_02004ea8:
    cmp r3, r1
    mov r5, r5, lsl #0x1
    bgt L_02004e5c
L_02004eb4:
    mov r0, #0x0
    bic r3, r1, #0x1f
L_02004ebc:
    mcr p15, 0x0, r0, c7, c10, 0x4
    mcr p15, 0x0, r3, c7, c5, 0x1
    mcr p15, 0x0, r3, c7, c14, 0x1
    add r3, r3, #0x20
    cmp r3, r4
    blt L_02004ebc
    ldmia sp!, {r4, r5, r6, r7, r8}
L_02004ed8:
    bx lr
}

