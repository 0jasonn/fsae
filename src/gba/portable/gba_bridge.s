; Entries between C++ and the assembly that is left, see tools/portable.py. Only for the portable build: an entry goes away when its
; callers or its routine are C++.

    .text
    .extern boomerang_move
    .extern boomerang_return
    .extern gba_L_02085a98
    .extern _Z27GetCellKindRelativeToEntityP9OBJ_WORK_ii
    .extern _Z26GetActTileRelativeToEntityP9OBJ_WORK_ss
    .extern _Z32GetCollisionDataRelativeToEntityP9OBJ_WORK_ii
    .extern _Z16GetCollisionDatatt
    .extern RemoveCheckSlot

    .thumb
; The entries of boomerangStepTable: Boomerang still needs the entity in r0 afterwards.
    .global boomerang_move_asm
    .type boomerang_move_asm, @function
boomerang_move_asm:
    push {r0, lr}
    bl boomerang_move
    pop {r0, pc}
    .size boomerang_move_asm, . - boomerang_move_asm

    .global boomerang_return_asm
    .type boomerang_return_asm, @function
boomerang_return_asm:
    push {r0, lr}
    bl boomerang_return
    pop {r0, pc}
    .size boomerang_return_asm, . - boomerang_return_asm

; The names ending in R1 keep the entity in r0 and return in r1: cell kind at the entity plus (r1, r2).
    .global GetCellKindRelativeR1
    .type GetCellKindRelativeR1, @function
GetCellKindRelativeR1:
    push {r0, lr}
    bl _Z27GetCellKindRelativeToEntityP9OBJ_WORK_ii
    b returnInR1
    .size GetCellKindRelativeR1, . - GetCellKindRelativeR1

; Act tile at the entity.
    .global GetActTileAtEntityR1
    .type GetActTileAtEntityR1, @function
GetActTileAtEntityR1:
    mov r1, #0
    mov r2, #0
; Act tile at the entity plus (r1, r2). PlCheckUnsafeFloor looks r3 up in its list of floor types when the act tile has bit 0x4000.
; The original leaves 0x4000 or a pointer there, both are not in the list.
    .global GetActTileRelativeR1
    .type GetActTileRelativeR1, @function
GetActTileRelativeR1:
    push {r0, lr}
    bl _Z26GetActTileRelativeToEntityP9OBJ_WORK_ss
    mov r3, #0x40
    lsl r3, r3, #8
returnInR1:
    add r1, r0, #0
    pop {r0, pc}
    .size GetActTileRelativeR1, . - GetActTileRelativeR1

; Collision byte at the entity plus (r1, r2).
    .global GetCollisionDataRelativeR1
    .type GetCollisionDataRelativeR1, @function
GetCollisionDataRelativeR1:
    push {r0, lr}
    bl _Z32GetCollisionDataRelativeToEntityP9OBJ_WORK_ii
    b returnInR1
    .size GetCollisionDataRelativeR1, . - GetCollisionDataRelativeR1

; Collision byte of the cell r1 in the layer r3.
    .global GetCollisionDataR1
    .type GetCollisionDataR1, @function
GetCollisionDataR1:
    push {r0, lr}
    add r0, r1, #0
    add r1, r3, #0
    bl _Z16GetCollisionDatatt
    b returnInR1
    .size GetCollisionDataR1, . - GetCollisionDataR1

; BOOL CheckEntityOverlapXY(Entity *a, Entity *b, s32 w, s32 h): the routine answers with the zero flag.
    .global CheckEntityOverlapXY
    .type CheckEntityOverlapXY, @function
CheckEntityOverlapXY:
    push {r4, lr}
    bl gba_L_02085a98
    beq noOverlap
    mov r0, #1
    pop {r4, pc}
noOverlap:
    mov r0, #0
    pop {r4, pc}
    .size CheckEntityOverlapXY, . - CheckEntityOverlapXY

; Keeps the entity in r0, which a caller in gba_core.s (0x02088198) passes on to PutObjWork.
    .global RemoveCheckSlot_asm
    .type RemoveCheckSlot_asm, @function
RemoveCheckSlot_asm:
    push {r0, lr}
    bl RemoveCheckSlot
    pop {r0, pc}
    .size RemoveCheckSlot_asm, . - RemoveCheckSlot_asm
