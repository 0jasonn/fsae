#include "sdk/init/init_startup.h"
#include "engine/cleanup_api.h"
#include "game/main.h"
#include "sdk/init/stub_init_api.h"
#include "sdk/runtime/runtime_math.h"

// Start-up helpers of the ARM9 image (crt0 support), mostly hand-written assembly.

// ARM9 entry point (TwlSDK crt0 _start), hand-written assembly: sets up the coprocessor, clears the shared work areas,
// runs the reset code blocks copied to ITCM, sets up the protection regions and the IRQ/SVC/SYS stacks, clears the
// stacks, palette and OAM, autoloads, clears the BSS, installs the IRQ handler, runs the start-up hooks and static
// initializers, waits for VCOUNT 0 and jumps to main with lr = 0xffff0000.
asm void Entry(void) {
    nofralloc
    mov ip, #0x4000000
    str ip, [ip, #0x208]
    bl INITi_InitCoprocessor
    mov r0, #0x0
    ldr r1, =0x2ffff80
    ldr r2, =0x68
    bl INITi_CpuClear32
    mov r0, #0x0
    ldr r1, =0x2fffff0
    ldr r2, =0x10
    bl INITi_CpuClear32
    mov r0, #0x0
    ldr r1, =0x2000620
    ldr r2, =0x39e0
    bl INITi_CpuClear32
    ldr r1, =0x2fffc40
    ldrh r2, [r1, #0x0]
    cmp r2, #0x0
    moveq r2, #0x1
    streqh r2, [r1, #0x0]
    ldr r1, =INITi_SyncWithArm7
    ldr r2, =0x1ff8000
    add r3, r2, #0x28
L_copy_first_block:
    ldr r0, [r1], #0x4
    str r0, [r2], #0x4
    cmp r2, r3
    blt L_copy_first_block
    ldr r0, =0x2fffc28
    mov r1, #0x1
    strh r1, [r0, #0x0]
    ldr r0, =0x2fffc24
    ldr r1, =0x2fffc26
    ldr r2, =0x1ff8000
    blx r2
    bl INITi_IsRunOnTwl
    bne L_init_region
    // 0x02004fc8 is a code block between the module parameters and BuildInfo (no symbol in the ROM's relocations).
    ldr r1, =0x2004fc8
    ldr r2, =0x1ff8000
    add r3, r2, #0x1c
L_copy_second_block:
    ldr r0, [r1], #0x4
    str r0, [r2], #0x4
    cmp r2, r3
    blt L_copy_second_block
    ldr r0, =0x2fffc28
    mov r1, #0x4
    ldr r2, =0x1ff8000
    blx r2
    bl INITi_IsRunOnTwl
    bne L_init_region
    ldr r1, =INITi_ChangeCpuClock
    ldr r2, =0x1ff8000
    add r2, r2, #0x1c
    mov r3, #0x34
L_copy_third_block:
    subs r3, r3, #0x4
    ldr r0, [r1, r3]
    str r0, [r2, r3]
    bgt L_copy_third_block
    mov r0, #0x1
    mov r1, #0x8
    blx r2
L_init_region:
    bl INITi_InitRegion
    mov r0, #0x13
    msr cpsr_c, r0
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    add r1, r1, #0x4000
    sub sp, r1, #0x40
    sub r1, sp, #0x40
    mov r0, #0x12
    msr cpsr_c, r0
    sub sp, r1, #0x4
    tst sp, #0x4
    subeq sp, sp, #0x4
    ldr r0, =0x400
    sub r1, r1, r0
    mov r0, #0x1f
    msr cpsr_fsxc, r0
    sub sp, r1, #0x4
    tst sp, #0x4
    subne sp, sp, #0x4
    mov r0, #0x0
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    mov r2, #0x4000
    bl INITi_CpuClear32
    mov r1, #0x0
    ldr r0, =0x5000000
    mov r2, #0x400
    bl INITi_Fill32
    ldr r0, =0x7000000
    mov r2, #0x400
    bl INITi_Fill32
    bl INITi_DoAutoload
    mov r1, #0x0
    ldr r3, =BuildInfo
    ldr r0, [r3, #0xc]
    ldr r2, [r3, #0x10]
    subs r2, r2, r0
    blgt INITi_Fill32
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    add r1, r1, #0x3fc0
    add r1, r1, #0x3c
    ldr r0, =OS_IrqHandler
    str r0, [r1, #0x0]
    bl INITi_IsRunOnTwl
    blne INITi_JumpToHaltLoop
    bl _fp_init
    bl Stub_02004ee0
    bl StaticInit_RunTable
    bl INITi_CallStaticInitializers
    ldr r1, =0x4000006
L_wait_vcount_zero:
    ldrh r0, [r1, #0x0]
    cmp r0, #0x0
    bne L_wait_vcount_zero
    ldr r1, =main
    ldr lr, =0xffff0000
    bx r1
}

// Tail-jumps to the halt loop (INITi_HaltLoop).
asm void INITi_JumpToHaltLoop(void) {
    nofralloc
    ldr ip, =INITi_HaltLoop
    bx ip
}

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
    ldr r1, =SDK_AUTOLOAD_DTCM_START
    orr r1, r1, #0xa
    mcr p15, 0x0, r1, c9, c1, 0x0
    mov r1, #0x50000
    orr r0, r0, r1
    mcr p15, 0x0, r0, c1, c0, 0x0
    bx lr
}


// Sets the eight protection regions, their cache/write-buffer bits and access permissions (one table for DS mode, one
// for TWL mode), enables the protection unit and caches, and invalidates both caches. Hand-written assembly (crt0);
// it calls INITi_IsRunOnTwl with lr saved in ip.
asm void INITi_InitRegion(void) {
    nofralloc
    mov ip, lr
    ldr r0, =0x4000033
    mcr p15, 0x0, r0, c6, c0, 0x0
    ldr r0, =SDK_AUTOLOAD_DTCM_START
    orr r0, r0, #0x1b
    mcr p15, 0x0, r0, c6, c4, 0x0
    ldr r0, =0x100002f
    mcr p15, 0x0, r0, c6, c5, 0x0
    ldr r0, =0xffff001d
    mcr p15, 0x0, r0, c6, c6, 0x0
    bl INITi_IsRunOnTwl
    bne L_twl_regions
    ldr r0, =0x2000031
    mcr p15, 0x0, r0, c6, c1, 0x0
    ldr r0, =0x2f80025
    mcr p15, 0x0, r0, c6, c2, 0x0
    ldr r0, =0x8000035
    mcr p15, 0x0, r0, c6, c3, 0x0
    ldr r0, =0x2ffc01b
    mcr p15, 0x0, r0, c6, c7, 0x0
    mov r0, #0x4a
    mcr p15, 0x0, r0, c2, c0, 0x1
    mov r0, #0x4a
    mcr p15, 0x0, r0, c2, c0, 0x0
    mov r0, #0xa
    mcr p15, 0x0, r0, c3, c0, 0x0
    ldr r0, =0x5101011
    mcr p15, 0x0, r0, c5, c0, 0x3
    ldr r0, =0x15111011
    mcr p15, 0x0, r0, c5, c0, 0x2
    b L_enable_protection
L_twl_regions:
    ldr r0, =0x2000031
    mcr p15, 0x0, r0, c6, c1, 0x0
    ldr r0, =0x27ff017
    mcr p15, 0x0, r0, c6, c2, 0x0
    ldr r0, =0x8000035
    mcr p15, 0x0, r0, c6, c3, 0x0
    ldr r0, =0x2fff017
    mcr p15, 0x0, r0, c6, c7, 0x0
    mov r0, #0x42
    mcr p15, 0x0, r0, c2, c0, 0x1
    mov r0, #0x42
    mcr p15, 0x0, r0, c2, c0, 0x0
    mov r0, #0x2
    mcr p15, 0x0, r0, c3, c0, 0x0
    ldr r0, =0x5101011
    mcr p15, 0x0, r0, c5, c0, 0x3
    ldr r0, =0x15111111
    mcr p15, 0x0, r0, c5, c0, 0x2
L_enable_protection:
    mrc p15, 0x0, r0, c1, c0, 0x0
    ldr r1, =0x5005
    orr r0, r0, r1
    mcr p15, 0x0, r0, c1, c0, 0x0
    mov r1, #0x0
    mcr p15, 0x0, r1, c7, c6, 0x0
    mcr p15, 0x0, r1, c7, c5, 0x0
    bx ip
}

// Copies every autoload block of the DS-mode module table (and, in TWL mode, of the DSi table) to its destination,
// shelters its static initializers, clears its BSS and flushes the caches over it, then runs AutoloadCallback.
// Hand-written assembly (TwlSDK crt0): mcr cache instructions and registers kept live on the stack across calls.
asm void INITi_DoAutoload(void) {
    nofralloc
    stmdb sp!, {lr}
    ldr r1, =BuildInfo
    ldr r0, [r1, #0x14]
    bl INITi_UncompressBackward
    ldr r0, =BuildInfo
    ldr ip, [r0, #0x0]
    ldr r3, [r0, #0x4]
    ldr r1, [r0, #0x8]
L_static_block:
    cmp ip, r3
    bge L_static_done
    stmdb sp!, {r3}
    ldr r0, [ip], #0x4
    ldr r2, [ip], #0x4
    stmdb sp!, {r0}
    bl INITi_Copy32
    stmdb sp!, {r0, r1}
    ldr r0, [ip], #0x4
    stmdb sp!, {ip}
    bl INITi_ShelterStaticInitializer
    ldmia sp!, {ip}
    ldmia sp!, {r0}
    mov r1, #0x0
    ldr r2, [ip], #0x4
    bl INITi_Fill32
    ldmia sp!, {r1, r2}
    mov r3, #0x1000000
    cmp r2, r3
    movge r3, #0x2000000
    cmpge r3, r2
    bgt L_static_next
    ldr r3, =SDK_AUTOLOAD_DTCM_START
    cmp r2, r3
    addge r3, r3, #0x4000
    cmpge r3, r2
    bgt L_static_next
    bic r2, r2, #0x1f
L_static_flush:
    cmp r2, r0
    bge L_static_next
    mcr p15, 0x0, r2, c7, c14, 0x1
    mcr p15, 0x0, r2, c7, c5, 0x1
    add r2, r2, #0x20
    b L_static_flush
L_static_next:
    ldmia sp!, {r3}
    b L_static_block
L_static_done:
    bl INITi_IsRunOnTwl
    bne L_finish
    ldr r1, =0x2ffe1cc
    ldr r0, [r1, #0x0]
    cmp r0, #0x0
    beq L_finish
    ldr r1, =0x2004fb0
    ldr r0, [r1, #0xc]
    bl INITi_UncompressBackward
    ldr r0, =0x2004fb0
    ldr ip, [r0, #0x0]
    ldr r3, [r0, #0x4]
    ldr r1, [r0, #0x8]
L_ltd_block:
    cmp ip, r3
    bge L_finish
    stmdb sp!, {r3}
    ldr r0, [ip], #0x4
    ldr r2, [ip], #0x4
    stmdb sp!, {r0}
    bl INITi_Copy32
    stmdb sp!, {r0, r1}
    ldr r0, [ip], #0x4
    stmdb sp!, {ip}
    bl INITi_ShelterStaticInitializer
    ldmia sp!, {ip}
    ldmia sp!, {r0}
    mov r1, #0x0
    ldr r2, [ip], #0x4
    bl INITi_Fill32
    ldmia sp!, {r1, r2}
    mov r3, #0x1000000
    cmp r2, r3
    movge r3, #0x2000000
    cmpge r3, r2
    bgt L_ltd_next
    ldr r3, =SDK_AUTOLOAD_DTCM_START
    cmp r2, r3
    addge r3, r3, #0x4000
    cmpge r3, r2
    bgt L_ltd_next
    bic r2, r2, #0x1f
L_ltd_flush:
    cmp r2, r0
    bge L_ltd_next
    mcr p15, 0x0, r2, c7, c14, 0x1
    mcr p15, 0x0, r2, c7, c5, 0x1
    add r2, r2, #0x20
    b L_ltd_flush
L_ltd_next:
    ldmia sp!, {r3}
    b L_ltd_block
L_finish:
    mov r0, #0x0
    mcr p15, 0x0, r0, c7, c10, 0x4
    ldr r0, =BuildInfo
    ldr r1, =0x2004fb0
    ldmia sp!, {lr}
    b AutoloadCallback
}
