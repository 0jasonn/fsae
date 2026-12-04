#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Double-precision addition (r1:r0 + r3:r2, result in r1:r0) of the compiler runtime. Operands of different sign are
// forwarded to the subtraction routine below (func_0200ce3c is its second instruction).
extern "C" {
asm void _dadd(void) {
    nofralloc
    stmdb sp!, {r4, lr}
    eors ip, r1, r3
    eormi r3, r3, #0x80000000
    bmi func_0200ce3c
    subs ip, r0, r2
    sbcs lr, r1, r3
    bhs L_0200cb28
    adds r2, r2, ip
    adc r3, r3, lr
    subs r0, r0, ip
    sbc r1, r1, lr
L_0200cb28:
    mov lr, #0x80000000
    mov ip, r1, lsr #0x14
    orr r1, lr, r1, lsl #0xb
    orr r1, r1, r0, lsr #0x15
    mov r0, r0, lsl #0xb
    movs r4, ip, lsl #0x15
    cmnne r4, #0x200000
    beq L_0200cc24
    mov r4, r3, lsr #0x14
    orr r3, lr, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs lr, r4, lsl #0x15
    beq L_0200cc6c
L_0200cb60:
    subs r4, ip, r4
    beq L_0200cbb8
    cmp r4, #0x20
    ble L_0200cb9c
    cmp r4, #0x38
    movge r4, #0x3f
    sub r4, r4, #0x20
    rsb lr, r4, #0x20
    orrs lr, r2, r3, lsl lr
    mov r2, r3, lsr r4
    orrne r2, r2, #0x1
    adds r0, r0, r2
    adcs r1, r1, #0x0
    blo L_0200cbe0
    b L_0200cbc4
L_0200cb9c:
    rsb lr, r4, #0x20
    movs lr, r2, lsl lr
    rsb lr, r4, #0x20
    mov r2, r2, lsr r4
    orr r2, r2, r3, lsl lr
    mov r3, r3, lsr r4
    orrne r2, r2, #0x1
L_0200cbb8:
    adds r0, r0, r2
    adcs r1, r1, r3
    blo L_0200cbe0
L_0200cbc4:
    add ip, ip, #0x1
    and r4, r0, #0x1
    movs r1, r1, rrx
    orr r0, r4, r0, rrx
    mov lr, ip, lsl #0x15
    cmn lr, #0x200000
    beq L_0200cdf0
L_0200cbe0:
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    mov r1, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    tst r2, #0x80000000
    ldmeqia sp!, {r4, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqia sp!, {r4, lr}
    bxeq lr
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmia sp!, {r4, lr}
    bx lr
L_0200cc24:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bics ip, ip, #0x800
    beq L_0200cc90
    orrs r4, r0, r1, lsl #0x1
    bne L_0200cdcc
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    beq L_0200cdb8
    cmn r4, #0x200000
    bne L_0200cdb8
    orrs r4, r2, r3, lsl #0x1
    beq L_0200cdb8
    b L_0200cdcc
L_0200cc6c:
    cmp r4, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bic ip, ip, #0x800
    bics r4, r4, #0x800
    beq L_0200ccfc
    orrs r4, r2, r3, lsl #0x1
    bne L_0200cdcc
    b L_0200cdb8
L_0200cc90:
    orrs r4, r0, r1, lsl #0x1
    beq L_0200ccd0
    mov ip, #0x1
    bic r1, r1, #0x80000000
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    cmnne r4, #0x200000
    mov r4, r4, lsr #0x15
    orr r4, r4, lr, lsr #0x14
    beq L_0200cc6c
    orr r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    b L_0200cb60
L_0200ccd0:
    mov ip, r3, lsr #0x14
    mov r1, r3, lsl #0xb
    orr r1, r1, r2, lsr #0x15
    mov r0, r2, lsl #0xb
    movs r4, ip, lsl #0x15
    beq L_0200cd84
    cmn r4, #0x200000
    bne L_0200cd84
    orrs r4, r0, r1, lsl #0x1
    beq L_0200cdb8
    b L_0200cdd0
L_0200ccfc:
    orrs r4, r2, r3, lsl #0x1
    beq L_0200cd94
    mov r4, #0x1
    bic r3, r3, #0x80000000
    cmp r1, #0x0
    bpl L_0200cd20
    orr ip, ip, lr, lsr #0x14
    orr r4, r4, lr, lsr #0x14
    b L_0200cb60
L_0200cd20:
    adds r0, r0, r2
    adcs r1, r1, r3
    blo L_0200cd40
    add ip, ip, #0x1
    and r4, r0, #0x1
    movs r1, r1, rrx
    mov r0, r0, rrx
    orr r0, r0, r4
L_0200cd40:
    cmp r1, #0x0
    subges ip, ip, #0x1
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmeqia sp!, {r4, lr}
    bxeq lr
    tst r2, #0x80000000
    ldmeqia sp!, {r4, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqia sp!, {r4, lr}
    bxeq lr
L_0200cd84:
    mov r1, r3
    mov r0, r2
    ldmia sp!, {r4, lr}
    bx lr
L_0200cd94:
    cmp r1, #0x0
    subges ip, ip, #0x1
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmia sp!, {r4, lr}
    bx lr
L_0200cdb8:
    ldr r1, =0x7ff00000
    orr r1, lr, r1
    mov r0, #0x0
    ldmia sp!, {r4, lr}
    bx lr
L_0200cdcc:
    mov r1, r3
L_0200cdd0:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmia sp!, {r4, lr}
    bx lr
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmia sp!, {r4, lr}
    bx lr
L_0200cdf0:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    ldr r1, =0x7ff00000
    orr r1, lr, r1
    mov r0, #0x0
    ldmia sp!, {r4, lr}
    bx lr
}
}
