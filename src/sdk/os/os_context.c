#include "sdk/os/os_thread.h"
#include "sdk/os/cp_context.h"

// OS_InitContext (0x02017e4c): fills a thread's saved context (pc = function + 4, sp, cpsr 0x1f or 0x3f when the entry
// address has the thumb bit, all other registers 0). Hand-written assembly in the original (NitroSDK os_context.c): the
// `ands r1,r1,#1; movne r1,#0x3f; moveq r1,#0x1f` block reuses r1 after the stores, which mwcc never schedules (C drafts: 5 diff words).
asm void OS_InitContext(register OsThread *context, register void (*function)(void), register u32 stack) {
    nofralloc
    add r1, r1, #4
    str r1, [r0, #0x40]
    str r2, [r0, #0x44]
    sub r2, r2, #0x40
    tst r2, #4
    subne r2, r2, #4
    str r2, [r0, #0x38]
    ands r1, r1, #1
    movne r1, #0x3f
    moveq r1, #0x1f
    str r1, [r0]
    mov r1, #0
    str r1, [r0, #4]
    str r1, [r0, #8]
    str r1, [r0, #0xc]
    str r1, [r0, #0x10]
    str r1, [r0, #0x14]
    str r1, [r0, #0x18]
    str r1, [r0, #0x1c]
    str r1, [r0, #0x20]
    str r1, [r0, #0x24]
    str r1, [r0, #0x28]
    str r1, [r0, #0x2c]
    str r1, [r0, #0x30]
    str r1, [r0, #0x34]
    str r1, [r0, #0x3c]
    bx lr

}

// Context save/restore: hand-written ARM in the SDK.
asm u32 OS_SaveContext(register OsThread *context) {
    nofralloc
    stmdb sp!, {r0, lr}
    add r0, r0, #0x48
    ldr r1, =CP_SaveContext
    blx r1
    ldmia sp!, {r0, lr}
    add r1, r0, #0x0
    mrs r2, cpsr
    str r2, [r1], #0x4
    mov r0, #0xd3
    msr cpsr_c, r0
    str sp, [r1, #0x40]
    msr cpsr_c, r2
    mov r0, #0x1
    stmia r1, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, ip, sp, lr}
    add r0, pc, #0x8
    str r0, [r1, #0x3c]
    mov r0, #0x0
    bx lr
}

asm void OS_LoadContext(register OsThread *context) {
    nofralloc
    stmdb sp!, {r0, lr}
    add r0, r0, #0x48
    ldr r1, =CPi_RestoreContext
    blx r1
    ldmia sp!, {r0, lr}
    mrs r1, cpsr
    bic r1, r1, #0x1f
    orr r1, r1, #0xd3
    msr cpsr_c, r1
    ldr r1, [r0], #0x4
    msr spsr_fsxc, r1
    ldr sp, [r0, #0x40]
    ldr lr, [r0, #0x3c]
    ldmia r0, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, ip, sp, lr}^
    mov r0, r0
    stmdb sp!, {r0, r1}
    ldr r0, =0x4000280
L_02017f48:
    ldr r1, [r0, #0x0]
    ands r1, r1, #0x8000
    bne L_02017f48
    ldmia sp!, {r0, r1}
    subs pc, lr, #0x4
}

