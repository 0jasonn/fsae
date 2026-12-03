#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Signed 64-bit division helper (r1:r0 / r3:r2) with two entry points: the symbol address returns the remainder (sign
// of the dividend), the second push 0x10 bytes further returns the quotient. A zero divisor returns immediately, two
// 32-bit operands use _s32_div_f, everything else runs the shift-subtract long division on the absolute values.
extern "C" {
asm void _ll_sdiv(void) {
    nofralloc
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, r1
    orr r4, r4, #0x1
    b L_0200d760
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    eor r4, r1, r3
    mov r4, r4, asr #0x1
    mov r4, r4, lsl #0x1
L_0200d760:
    orrs r5, r3, r2
    bne L_0200d770
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
L_0200d770:
    mov r5, r0, lsr #0x1f
    add r5, r5, r1
    mov r6, r2, lsr #0x1f
    add r6, r6, r3
    orrs r6, r5, r6
    bne L_0200d7a4
    mov r1, r2
    bl _s32_div_f
    ands r4, r4, #0x1
    movne r0, r1
    mov r1, r0, asr #0x1f
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
L_0200d7a4:
    cmp r1, #0x0
    bge L_0200d7b4
    rsbs r0, r0, #0x0
    rsc r1, r1, #0x0
L_0200d7b4:
    cmp r3, #0x0
    bge L_0200d7c4
    rsbs r2, r2, #0x0
    rsc r3, r3, #0x0
L_0200d7c4:
    orrs r5, r1, r0
    beq L_0200d8e8
    mov r5, #0x0
    mov r6, #0x1
    cmp r3, #0x0
    bmi L_0200d7f0
L_0200d7dc:
    add r5, r5, #0x1
    adds r2, r2, r2
    adcs r3, r3, r3
    bpl L_0200d7dc
    add r6, r6, r5
L_0200d7f0:
    cmp r1, #0x0
    blt L_0200d810
L_0200d7f8:
    cmp r6, #0x1
    beq L_0200d810
    sub r6, r6, #0x1
    adds r0, r0, r0
    adcs r1, r1, r1
    bpl L_0200d7f8
L_0200d810:
    mov r7, #0x0
    mov ip, #0x0
    mov r11, #0x0
    b L_0200d838
L_0200d820:
    orr ip, ip, #0x1
    subs r6, r6, #0x1
    beq L_0200d890
    adds r0, r0, r0
    adcs r1, r1, r1
    adcs r7, r7, r7
L_0200d838:
    subs r0, r0, r2
    sbcs r1, r1, r3
    sbcs r7, r7, #0x0
    adds ip, ip, ip
    adc r11, r11, r11
    cmp r7, #0x0
    bge L_0200d820
L_0200d854:
    subs r6, r6, #0x1
    beq L_0200d888
    adds r0, r0, r0
    adcs r1, r1, r1
    adc r7, r7, r7
    adds r0, r0, r2
    adcs r1, r1, r3
    adc r7, r7, #0x0
    adds ip, ip, ip
    adc r11, r11, r11
    cmp r7, #0x0
    bge L_0200d820
    b L_0200d854
L_0200d888:
    adds r0, r0, r2
    adc r1, r1, r3
L_0200d890:
    ands r7, r4, #0x1
    moveq r0, ip
    moveq r1, r11
    beq L_0200d8c8
    subs r7, r5, #0x20
    movge r0, r1, lsr r7
    bge L_0200d8ec
    rsb r7, r5, #0x20
    mov r0, r0, lsr r5
    orr r0, r0, r1, lsl r7
    mov r1, r1, lsr r5
    b L_0200d8c8
    mov r0, r1, lsr r7
    mov r1, #0x0
L_0200d8c8:
    cmp r4, #0x0
    blt L_0200d8d8
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
L_0200d8d8:
    rsbs r0, r0, #0x0
    rsc r1, r1, #0x0
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
L_0200d8e8:
    mov r0, #0x0
L_0200d8ec:
    mov r1, #0x0
    cmp r4, #0x0
    blt L_0200d8d8
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
}
}
