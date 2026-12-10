// MI_UncompressLZ8 (0x02016448) and MI_UncompressLZ16 (0x02016528): LZ77 (type 0x10) decoders for the BIOS-style stream.
// Both are hand-written assembly in the original (mi_uncompress.c): the ROM keeps every value in r0-r7 and lr (LZ8) or
// r0-r10, r11 and lr (LZ16) with the constants folded into the instructions, which mwcc cannot produce from C (the C drafts
// stayed 60+ diff words away). LZ8 writes with swpb, LZ16 gathers bytes into halfwords written with strheq.
#include "sdk/mi/mi_uncompress.h"

asm void MI_UncompressLZ8(register const void *src, register void *dst) {
    nofralloc
    stmdb sp!, {r4, r5, r6, r7, lr}
    ldr r5, [r0], #4
    mov r2, r5, lsr #8
    mov r7, #0
    tst r5, #0xf
    movne r7, #1
L_next_group:
    cmp r2, #0
    ble L_done
    ldrb lr, [r0], #1
    mov r4, #8
L_next_flag:
    subs r4, r4, #1
    blt L_next_group
    tst lr, #0x80
    bne L_copy_run
    ldrb r6, [r0], #1
    swpb r6, r6, [r1]
    add r1, r1, #1
    sub r2, r2, #1
    b L_run_done
L_copy_run:
    ldrb r5, [r0]
    cmp r7, #0
    moveq r6, #3
    beq L_run_length
    tst r5, #0xe0
    movne r6, #1
    bne L_run_length
    add r0, r0, #1
    and r6, r5, #0xf
    mov r6, r6, lsl #4
    tst r5, #0x10
    beq L_short_offset
    mov r6, r6, lsl #8
    ldrb r5, [r0], #1
    add r6, r6, r5, lsl #4
    add r6, r6, #0x100
L_short_offset:
    add r6, r6, #0x11
    ldrb r5, [r0]
L_run_length:
    add r3, r6, r5, asr #4
    add r0, r0, #1
    and r5, r5, #0xf
    mov ip, r5, lsl #8
    ldrb r6, [r0], #1
    orr r5, r6, ip
    add ip, r5, #1
    sub r2, r2, r3
L_copy_loop:
    ldrb r5, [r1, -ip]
    swpb r5, r5, [r1]
    add r1, r1, #1
    subs r3, r3, #1
    bgt L_copy_loop
L_run_done:
    cmp r2, #0
    movgt lr, lr, lsl #1
    bgt L_next_flag
    b L_next_group
L_done:
    ldmia sp!, {r4, r5, r6, r7, lr}
    bx lr

}

asm void MI_UncompressLZ16(register const void *src, register void *dst) {
    nofralloc
    stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
    mov r3, #0
    ldr r8, [r0], #4
    mov r10, r8, lsr #8
    mov r2, #0
    mov r11, #0
    tst r8, #0xf
    movne r11, #1
L_next_group:
    cmp r10, #0
    ble L_done
    ldrb r6, [r0], #1
    mov r7, #8
L_next_flag:
    subs r7, r7, #1
    blt L_next_group
    tst r6, #0x80
    bne L_copy_run
    ldrb r9, [r0], #1
    orr r3, r3, r9, lsl r2
    sub r10, r10, #1
    eors r2, r2, #8
    streqh r3, [r1], #2
    moveq r3, #0
    b L_run_done
L_copy_run:
    ldrb r9, [r0]
    cmp r11, #0
    moveq r8, #3
    beq L_run_length
    tst r9, #0xe0
    movne r8, #1
    bne L_run_length
    add r0, r0, #1
    and r8, r9, #0xf
    mov r8, r8, lsl #4
    tst r9, #0x10
    beq L_short_offset
    mov r8, r8, lsl #8
    ldrb r9, [r0], #1
    add r8, r8, r9, lsl #4
    add r8, r8, #0x100
L_short_offset:
    add r8, r8, #0x11
    ldrb r9, [r0]
L_run_length:
    add r5, r8, r9, asr #4
    ldrb r9, [r0], #1
    and r8, r9, #0xf
    mov r4, r8, lsl #8
    ldrb r9, [r0], #1
    orr r8, r9, r4
    add r4, r8, #1
    rsb r8, r2, #8
    and r9, r4, #1
    eor lr, r8, r9, lsl #3
    sub r10, r10, r5
L_copy_loop:
    eor lr, lr, #8
    rsb r8, r2, #8
    add r8, r4, r8, lsr #3
    mov r8, r8, lsr #1
    mov r8, r8, lsl #1
    ldrh r9, [r1, -r8]
    mov r8, #0xff
    and r8, r9, r8, lsl lr
    mov r8, r8, asr lr
    orr r3, r3, r8, lsl r2
    eors r2, r2, #8
    streqh r3, [r1], #2
    moveq r3, #0
    subs r5, r5, #1
    bgt L_copy_loop
L_run_done:
    cmp r10, #0
    movgt r6, r6, lsl #1
    bgt L_next_flag
    b L_next_group
L_done:
    ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
    bx lr

}
