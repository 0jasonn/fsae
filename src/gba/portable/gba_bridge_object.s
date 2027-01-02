; Entries between the C++ version of gba_object.s and the assembly of the players (gba_core.s, gba_misc.s, gba_actor.s), see
; tools/portable.py. Only for the portable build: an entry goes away when its callers are C++.

    .text
    .extern _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h
    .extern _Z26UpdateAnimationSingleFrameP9OBJ_WORK_
    .extern _Z20InitAnimationLoadGfxP9OBJ_WORK_hh
    .extern UpdateProjectileLayer
    .extern SnapToCellCenter
    .extern gba_L_020861ac
    .extern _Z16ReflectDirectionP9OBJ_WORK_t
    .extern _Z13GravityUpdateP9OBJ_WORK_i
    .extern _Z16HandleTileHazardP9OBJ_WORK_
    .extern PlGetWork
    .extern CheckEntityOverlap
    .extern CheckOverlapFacing
    .extern GetEntityCell
    .extern GetCellKindAhead

    .thumb
; int callPlayerRoutine(Entity *e, EntityFunc routine): calls a player routine with e in r0 and its PlayerData in r1. Saves
; r4 to r11, which the assembly does not keep. Some routines answer with the zero flag, some return from their caller (they drop
; one return address). Result: 0 the routine came back with the zero flag set, 1 with the flag clear, 2 it returned from its caller.
    .global callPlayerRoutine
    .type callPlayerRoutine, @function
callPlayerRoutine:
    push {r4, r5, r6, r7, lr}
    mov r4, r8
    mov r5, r9
    mov r6, r10
    mov r7, r11
    push {r4, r5, r6, r7}
    add r4, r1, #0
    bl PlGetWork
    bl enterRoutine
    mov r0, #2
    b restoreRegisters
enterRoutine:
    push {lr}
    bl jumpToRoutine
    pop {r3}
    beq cameBackZero
    mov r0, #1
    b restoreRegisters
cameBackZero:
    mov r0, #0
restoreRegisters:
    pop {r4, r5, r6, r7}
    mov r8, r4
    mov r9, r5
    mov r10, r6
    mov r11, r7
    pop {r4, r5, r6, r7, pc}
jumpToRoutine:
    bx r4
    .size callPlayerRoutine, . - callPlayerRoutine

; The entries from here on keep the entity in r0.

; Steps of the players.
    .global _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h_asm
    .type _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h_asm, @function
_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h_asm:
    push {r0, lr}
    bl _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h
    pop {r0, pc}
    .size _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h_asm, . - _Z22UpdateAnimationLoadGfxP9OBJ_WORK_h_asm

; Steps of set00.
    .global _Z26UpdateAnimationSingleFrameP9OBJ_WORK__asm
    .type _Z26UpdateAnimationSingleFrameP9OBJ_WORK__asm, @function
_Z26UpdateAnimationSingleFrameP9OBJ_WORK__asm:
    push {r0, lr}
    bl _Z26UpdateAnimationSingleFrameP9OBJ_WORK_
    pop {r0, pc}
    .size _Z26UpdateAnimationSingleFrameP9OBJ_WORK__asm, . - _Z26UpdateAnimationSingleFrameP9OBJ_WORK__asm

; PlInit.
    .global _Z20InitAnimationLoadGfxP9OBJ_WORK_hh_asm
    .type _Z20InitAnimationLoadGfxP9OBJ_WORK_hh_asm, @function
_Z20InitAnimationLoadGfxP9OBJ_WORK_hh_asm:
    push {r0, lr}
    bl _Z20InitAnimationLoadGfxP9OBJ_WORK_hh
    pop {r0, pc}
    .size _Z20InitAnimationLoadGfxP9OBJ_WORK_hh_asm, . - _Z20InitAnimationLoadGfxP9OBJ_WORK_hh_asm

; Steps of the players.
    .global UpdateProjectileLayer_asm
    .type UpdateProjectileLayer_asm, @function
UpdateProjectileLayer_asm:
    push {r0, lr}
    bl UpdateProjectileLayer
    pop {r0, pc}
    .size UpdateProjectileLayer_asm, . - UpdateProjectileLayer_asm

; The lower layer, for the players.
    .global gba_L_020861ac_asm
    .type gba_L_020861ac_asm, @function
gba_L_020861ac_asm:
    push {r0, lr}
    bl gba_L_020861ac
    pop {r0, pc}
    .size gba_L_020861ac_asm, . - gba_L_020861ac_asm

; Keeps the player in r1, too (PlFloorJumpLeft).
    .global SnapToCellCenter_asm
    .type SnapToCellCenter_asm, @function
SnapToCellCenter_asm:
    push {r0, r1, lr}
    bl SnapToCellCenter
    pop {r0, r1, pc}
    .size SnapToCellCenter_asm, . - SnapToCellCenter_asm

; Keeps the wall flags in r1 (tamaMove2Reflect).
    .global _Z16ReflectDirectionP9OBJ_WORK_t_asm
    .type _Z16ReflectDirectionP9OBJ_WORK_t_asm, @function
_Z16ReflectDirectionP9OBJ_WORK_t_asm:
    push {r1, lr}
    bl _Z16ReflectDirectionP9OBJ_WORK_t
    pop {r1, pc}
    .size _Z16ReflectDirectionP9OBJ_WORK_t_asm, . - _Z16ReflectDirectionP9OBJ_WORK_t_asm

; The callers (set00 and others) test the zero flag of the result.
    .global _Z13GravityUpdateP9OBJ_WORK_i_asm
    .type _Z13GravityUpdateP9OBJ_WORK_i_asm, @function
_Z13GravityUpdateP9OBJ_WORK_i_asm:
    push {lr}
    bl _Z13GravityUpdateP9OBJ_WORK_i
    cmp r0, #0
    pop {pc}
    .size _Z13GravityUpdateP9OBJ_WORK_i_asm, . - _Z13GravityUpdateP9OBJ_WORK_i_asm

    .global _Z16HandleTileHazardP9OBJ_WORK__asm
    .type _Z16HandleTileHazardP9OBJ_WORK__asm, @function
_Z16HandleTileHazardP9OBJ_WORK__asm:
    push {lr}
    bl _Z16HandleTileHazardP9OBJ_WORK_
    cmp r0, #0
    pop {pc}
    .size _Z16HandleTileHazardP9OBJ_WORK__asm, . - _Z16HandleTileHazardP9OBJ_WORK__asm

; The overlap tests for the players: zero flag clear when they overlap, r0 to r3 stay.
    .global TestEntityOverlap
    .type TestEntityOverlap, @function
TestEntityOverlap:
    push {r0, r1, r2, r3, lr}
    bl CheckEntityOverlap
    b flagResult
    .size TestEntityOverlap, . - TestEntityOverlap

    .global TestOverlapFacing
    .type TestOverlapFacing, @function
TestOverlapFacing:
    push {r0, r1, r2, r3, lr}
    bl CheckOverlapFacing
flagResult:
    cmp r0, #0
    pop {r0, r1, r2, r3, pc}
    .size TestOverlapFacing, . - TestOverlapFacing

; The cell in front of the entity in r0 (kept), by its animationState: r1 = its kind, r2 = its offset in a map of u16.
    .global GetEntityCellAndFacing
    .type GetEntityCellAndFacing, @function
GetEntityCellAndFacing:
    push {r0, lr}
    bl GetEntityCell
    lsl r2, r0, #1
    pop {r0, r3}
    mov lr, r3
    mov r1, #0x2a
    ldrb r1, [r0, r1]
; The cell next to the one with the offset r2, to the side r1: the same results.
    .global GetCellKindAhead_asm
    .type GetCellKindAhead_asm, @function
GetCellKindAhead_asm:
    lsr r2, r2, #1
    push {r0, r2, lr}
    add r2, sp, #4
    bl GetCellKindAhead
    add r1, r0, #0
    pop {r0, r2}
    lsl r2, r2, #1
    pop {pc}
    .size GetEntityCellAndFacing, . - GetEntityCellAndFacing
