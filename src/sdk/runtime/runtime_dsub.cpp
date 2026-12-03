#include "global.h"
#include "types.h"
#include "sdk/runtime/runtime_math.h"

// Double-precision subtraction (r1:r0 - r3:r2, result in r1:r0) of the compiler runtime. Operands of different sign are
// forwarded to the addition routine (func_0200cb0c is its second instruction).
extern "C" {
asm void _dsub(void) {
    nofralloc
    stmdb sp!, {r4, lr}
    eors ip, r1, r3
    eormi r3, r3, #0x80000000
    bmi func_0200cb0c
    subs ip, r0, r2
    sbcs lr, r1, r3
    bhs L_0200ce5c
    eor lr, lr, #0x80000000
    adds r2, r2, ip
    adc r3, r3, lr
    subs r0, r0, ip
    sbc r1, r1, lr
L_0200ce5c:
    mov lr, #0x80000000
    mov ip, r1, lsr #0x14
    orr r1, lr, r1, lsl #0xb
    orr r1, r1, r0, lsr #0x15
    mov r0, r0, lsl #0xb
    movs r4, ip, lsl #0x15
    cmnne r4, #0x200000
    beq L_0200d060
    mov r4, r3, lsr #0x14
    orr r3, lr, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs lr, r4, lsl #0x15
    beq L_0200d0a8
L_0200ce94:
    subs r4, ip, r4
    beq L_0200cf3c
    cmp r4, #0x20
    ble L_0200ced0
    cmp r4, #0x38
    movge r4, #0x3f
    sub r4, r4, #0x20
    rsb lr, r4, #0x20
    orrs lr, r2, r3, lsl lr
    mov r2, r3, lsr r4
    orrne r2, r2, #0x1
    subs r0, r0, r2
    sbcs r1, r1, #0x0
    bmi L_0200cef8
    b L_0200cfe8
L_0200ced0:
    rsb lr, r4, #0x20
    movs lr, r2, lsl lr
    rsb lr, r4, #0x20
    mov r2, r2, lsr r4
    orr r2, r2, r3, lsl lr
    mov r3, r3, lsr r4
    orrne r2, r2, #0x1
    subs r0, r0, r2
    sbcs r1, r1, r3
    bpl L_0200cfe8
L_0200cef8:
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
L_0200cf3c:
    subs r0, r0, r2
    sbc r1, r1, r3
    orrs lr, r1, r0
    beq L_0200d1cc
    mov lr, ip, lsl #0x14
    and lr, lr, #0x80000000
    bic ip, ip, #0x800
    cmp r1, #0x0
    bmi L_0200cfc4
    bne L_0200cf74
    sub ip, ip, #0x20
    movs r1, r0
    mov r0, #0x0
    bmi L_0200cf90
L_0200cf74:
    clz r4, r1
    movs r1, r1, lsl r4
    rsb r4, r4, #0x20
    orr r1, r1, r0, lsr r4
    rsb r4, r4, #0x20
    mov r0, r0, lsl r4
    sub ip, ip, r4
L_0200cf90:
    cmp ip, #0x0
    bgt L_0200cfcc
    rsb ip, ip, #0xc
    cmp ip, #0x20
    movge r0, r1
    movge r1, #0x0
    subge ip, ip, #0x20
    rsb r4, ip, #0x20
    mov r0, r0, lsr ip
    orr r0, r0, r1, lsl r4
    orr r1, lr, r1, lsr ip
    ldmia sp!, {r4, lr}
    bx lr
L_0200cfc4:
    cmp r1, #0x0
    subges ip, ip, #0x1
L_0200cfcc:
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmia sp!, {r4, lr}
    bx lr
L_0200cfe8:
    mov lr, ip, lsl #0x14
    and lr, lr, #0x80000000
    bic ip, ip, #0x800
    cmp r1, #0x0
    bne L_0200d00c
    sub ip, ip, #0x20
    movs r1, r0
    mov r0, #0x0
    bmi L_0200d028
L_0200d00c:
    clz r4, r1
    movs r1, r1, lsl r4
    rsb r4, r4, #0x20
    orr r1, r1, r0, lsr r4
    rsb r4, r4, #0x20
    mov r0, r0, lsl r4
    sub ip, ip, r4
L_0200d028:
    cmp ip, #0x0
    orrgt ip, ip, lr, lsr #0x14
    bgt L_0200cef8
    rsb ip, ip, #0xc
    cmp ip, #0x20
    movge r0, r1
    movge r1, #0x0
    subge ip, ip, #0x20
    rsb r4, ip, #0x20
    mov r0, r0, lsr ip
    orr r0, r0, r1, lsl r4
    orr r1, lr, r1, lsr ip
    ldmia sp!, {r4, lr}
    bx lr
L_0200d060:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bics ip, ip, #0x800
    beq L_0200d0cc
    orrs r4, r0, r1, lsl #0x1
    bne L_0200d1a8
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    beq L_0200d194
    cmn r4, #0x200000
    bne L_0200d194
    orrs r4, r2, r3, lsl #0x1
    beq L_0200d1bc
    b L_0200d1a8
L_0200d0a8:
    cmp r4, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bic ip, ip, #0x800
    bics r4, r4, #0x800
    beq L_0200d144
    orrs r4, r2, r3, lsl #0x1
    bne L_0200d1a8
    b L_0200d194
L_0200d0cc:
    orrs r4, r0, r1, lsl #0x1
    beq L_0200d10c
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
    beq L_0200d0a8
    orr r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    b L_0200ce94
L_0200d10c:
    mov ip, r3, lsr #0x14
    mov r1, r3, lsl #0xb
    orr r1, r1, r2, lsr #0x15
    mov r0, r2, lsl #0xb
    movs r4, ip, lsl #0x15
    beq L_0200d138
    cmn r4, #0x200000
    bne L_0200d160
    orrs r4, r0, r1, lsl #0x1
    bne L_0200d1ac
    b L_0200d194
L_0200d138:
    orrs r4, r0, r1, lsl #0x1
    beq L_0200d1cc
    b L_0200d160
L_0200d144:
    orrs r4, r2, r3, lsl #0x1
    beq L_0200d170
    mov r4, #0x1
    bic r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    orr r4, r4, lr, lsr #0x14
    b L_0200ce94
L_0200d160:
    mov r1, r3
    mov r0, r2
    ldmia sp!, {r4, lr}
    bx lr
L_0200d170:
    cmp r1, #0x0
    subges ip, ip, #0x1
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmia sp!, {r4, lr}
    bx lr
L_0200d194:
    ldr r1, =0x7ff00000
    orr r1, lr, r1
    mov r0, #0x0
    ldmia sp!, {r4, lr}
    bx lr
L_0200d1a8:
    mov r1, r3
L_0200d1ac:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmia sp!, {r4, lr}
    bx lr
L_0200d1bc:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmia sp!, {r4, lr}
    bx lr
L_0200d1cc:
    mov r1, #0x0
    mov r0, #0x0
    ldmia sp!, {r4, lr}
    bx lr
}
}
