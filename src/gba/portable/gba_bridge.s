; C entries of assembly routines that take their arguments in other registers than C does. Only for the portable build while it still
; contains assembly: an entry goes away when its routine is written in C++.

    .text
    .extern HitTestPairCore

    .thumb
; BOOL HitTestPair(Entity *a, Entity *b): the routine takes the entities in r4 and r5.
    .global HitTestPair
    .type HitTestPair, @function
HitTestPair:
    push {r4, r5, lr}
    add r4, r0, #0
    add r5, r1, #0
    bl HitTestPairCore
    pop {r4, r5, pc}
    .size HitTestPair, . - HitTestPair
