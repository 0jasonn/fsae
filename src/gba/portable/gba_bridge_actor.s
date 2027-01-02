; Entries for the assembly (gba_core.s, gba_misc.s, gba_object.s) that calls the C++ of gba_actor, see tools/portable.py. Only for the
; portable build. In the item code r0 is the item slot, r9 the slot number and r10 the PlayerData; in the rest r0 is the entity of the
; player and r1 often the PlayerData. r0 is kept nearly everywhere.

    .text
    .extern PlEndItem
    .extern PlSetSlotAttackBits
    .extern PlSetSlotMoveLock
    .extern PlClearSlotMoveLock
    .extern PlSetSlotFacingLock
    .extern PlClearSlotFacingLock
    .extern PlFindItemObj
    .extern PlCreateItemObj
    .extern PlTryCreateItemObj
    .extern PlEnsureSwordObj
    .extern PlSetWeaponObj
    .extern PlItemInit
    .extern PlItemAnimate
    .extern PlItemSetMotion
    .extern PlIsKeyHeld
    .extern PlIsItemButtonHeld
    .extern PlIsItemButtonPressed
    .extern PlCheckChargeTap
    .extern _Z13PlCancelItemsP9OBJ_WORK_
    .extern PlCheckFacingWall
    .extern PlIsPushingWall
    .extern PlIsObjectInReach
    .extern PlTakeCarryEntity
    .extern PlFindObjectToLift
    .extern PlFindPlayerToLift
    .extern PlFindNextPlayerInFront
    .extern PlIsLiftBlocked
    .extern PlRunNewState
    .extern PlCheckNewState
    .extern PlSetNormalAction
    .extern PlSetRideAction
    .extern PlNextSubAction
    .extern PlClearHeldObject
    .extern _Z15PlResetToNormalP9OBJ_WORK_
    .extern PlStopMoveThisFrame
    .extern PlMoveStep
    .extern PlUpdateKnockback
    .extern PlUpdateAnimation
    .extern PlReadInputDirection
    .extern FindPair
    .extern PlRunFloorHandler
    .extern PlFloorHole
    .extern PlCheckLedgeJump
    .extern PlCheckJumpToUpperFloor
    .extern PlUpdateBootsDash
    .extern PlGetWork
    .extern PlGetWorkByNo
    .extern PlSetStandMotion_asm
    .extern HitCellAtEntity
    .extern HitCell

    .thumb
; ---- Item slots ----

; The same as PlEndItem, and returns from the routine that called it: there is no return address of its own on the stack.
    .global PlEndItemAndReturn
    .type PlEndItemAndReturn, @function
PlEndItemAndReturn:
    push {r0}
    b endItem
    .size PlEndItemAndReturn, . - PlEndItemAndReturn

    .global PlEndItem_asm
    .type PlEndItem_asm, @function
PlEndItem_asm:
    push {r0, lr}
endItem:
    mov r1, r10
    mov r2, r9
    bl PlEndItem
    pop {r0, pc}
    .size PlEndItem_asm, . - PlEndItem_asm

; These keep r1, too.
    .global PlSetSlotAttackBits_asm
    .type PlSetSlotAttackBits_asm, @function
PlSetSlotAttackBits_asm:
    push {r0, r1, lr}
    mov r0, r10
    mov r1, r9
    bl PlSetSlotAttackBits
    pop {r0, r1, pc}
    .size PlSetSlotAttackBits_asm, . - PlSetSlotAttackBits_asm

    .global PlSetSlotMoveLock_asm
    .type PlSetSlotMoveLock_asm, @function
PlSetSlotMoveLock_asm:
    push {r0, r1, lr}
    mov r0, r10
    mov r1, r9
    bl PlSetSlotMoveLock
    pop {r0, r1, pc}
    .size PlSetSlotMoveLock_asm, . - PlSetSlotMoveLock_asm

    .global PlClearSlotMoveLock_asm
    .type PlClearSlotMoveLock_asm, @function
PlClearSlotMoveLock_asm:
    push {r0, r1, lr}
    mov r0, r10
    mov r1, r9
    bl PlClearSlotMoveLock
    pop {r0, r1, pc}
    .size PlClearSlotMoveLock_asm, . - PlClearSlotMoveLock_asm

    .global PlSetSlotFacingLock_asm
    .type PlSetSlotFacingLock_asm, @function
PlSetSlotFacingLock_asm:
    push {r0, r1, lr}
    mov r0, r10
    mov r1, r9
    bl PlSetSlotFacingLock
    pop {r0, r1, pc}
    .size PlSetSlotFacingLock_asm, . - PlSetSlotFacingLock_asm

    .global PlClearSlotFacingLock_asm
    .type PlClearSlotFacingLock_asm, @function
PlClearSlotFacingLock_asm:
    push {r0, r1, lr}
    mov r0, r10
    mov r1, r9
    bl PlClearSlotFacingLock
    pop {r0, r1, pc}
    .size PlClearSlotFacingLock_asm, . - PlClearSlotFacingLock_asm

; Not equal: the item may create its object.
    .global PlCanCreateItemObj
    .type PlCanCreateItemObj, @function
PlCanCreateItemObj:
    push {r0, lr}
    mov r1, r10
    mov r2, r9
    bl PlFindItemObj
    cmp r0, #1
    sbc r0, r0 ; 0 if there is one already, else -1
    pop {r0, pc}
    .size PlCanCreateItemObj, . - PlCanCreateItemObj

; r1 = new item object, without the test for another one
    .global gba_L_02089310
    .type gba_L_02089310, @function
gba_L_02089310:
    push {r0, lr}
    mov r1, r10
    bl PlCreateItemObj
    b resultInR1
    .size gba_L_02089310, . - gba_L_02089310

; r1 = new item object, not equal. Equal if there is none: then r2 is the object that is in the way; func_020885a8 writes to it. When all
; objects are in use r2 is 0, and the original writes to address 0x68, too.
    .global gba_L_02089320
    .type gba_L_02089320, @function
gba_L_02089320:
    push {r0, r3, lr}
    mov r1, r10
    mov r2, r9
    add r3, sp, #4
    bl PlTryCreateItemObj
    add r1, r0, #0
    pop {r0, r2}
    beq notCreated
    mov r2, #1
notCreated:
    pop {pc}
    .size gba_L_02089320, . - gba_L_02089320

    .global PlEnsureSwordObj_asm
    .type PlEnsureSwordObj_asm, @function
PlEnsureSwordObj_asm:
    push {r0, lr}
    mov r1, r10
    bl PlEnsureSwordObj
    pop {r0, pc}
    .size PlEnsureSwordObj_asm, . - PlEnsureSwordObj_asm

    .global PlSetWeaponObj_asm
    .type PlSetWeaponObj_asm, @function
PlSetWeaponObj_asm:
    push {r0, lr}
    mov r1, r10
    mov r2, r9
    bl PlSetWeaponObj
    pop {r0, pc}
    .size PlSetWeaponObj_asm, . - PlSetWeaponObj_asm

    .global PlItemInit_asm
    .type PlItemInit_asm, @function
PlItemInit_asm:
    push {r0, lr}
    mov r1, r10
    mov r2, r9
    bl PlItemInit
    pop {r0, pc}
    .size PlItemInit_asm, . - PlItemInit_asm

; Keeps r1.
    .global PlItemAnimate_asm
    .type PlItemAnimate_asm, @function
PlItemAnimate_asm:
    push {r0, r1, lr}
    mov r1, r10
    bl PlItemAnimate
    pop {r0, r1, pc}
    .size PlItemAnimate_asm, . - PlItemAnimate_asm

; r3: motion. Keeps r1.
    .global PlItemSetMotion_asm
    .type PlItemSetMotion_asm, @function
PlItemSetMotion_asm:
    push {r0, r1, lr}
    mov r1, r10
    add r2, r3, #0
    bl PlItemSetMotion
    pop {r0, r1, pc}
    .size PlItemSetMotion_asm, . - PlItemSetMotion_asm

; Not equal: one of the keys r2 is held. This and the next two keep r1.
    .global gba_L_0208950c
    .type gba_L_0208950c, @function
gba_L_0208950c:
    push {r0, r1, lr}
    add r0, r2, #0
    bl PlIsKeyHeld
    b buttonResult
    .size gba_L_0208950c, . - gba_L_0208950c

; Not equal: the button of the item was pressed in this frame.
    .global gba_L_020894ec
    .type gba_L_020894ec, @function
gba_L_020894ec:
    push {r0, r1, lr}
    bl PlIsItemButtonPressed
    b buttonResult
    .size gba_L_020894ec, . - gba_L_020894ec

; Not equal: it is held.
    .global PlIsItemButtonHeld_asm
    .type PlIsItemButtonHeld_asm, @function
PlIsItemButtonHeld_asm:
    push {r0, r1, lr}
    bl PlIsItemButtonHeld
buttonResult:
    cmp r0, #0
    pop {r0, r1, pc}
    .size PlIsItemButtonHeld_asm, . - PlIsItemButtonHeld_asm

; Not equal: the charged sword taps the wall. r1 = PlayerData
    .global gba_L_020897c0
    .type gba_L_020897c0, @function
gba_L_020897c0:
    push {r0, lr}
    mov r1, r10
    bl PlCheckChargeTap
    mov r1, r10
    b resultInFlag
    .size gba_L_020897c0, . - gba_L_020897c0

; PlCancelItems, keeps r0 and r1.
    .global PlCancelItemsCore
    .type PlCancelItemsCore, @function
PlCancelItemsCore:
    push {r0, r1, lr}
    bl _Z13PlCancelItemsP9OBJ_WORK_
    pop {r0, r1, pc}
    .size PlCancelItemsCore, . - PlCancelItemsCore

; ---- What is in front of the player ----

; Equal: the side in front is blocked.
    .global PlCheckFacingWall_asm
    .type PlCheckFacingWall_asm, @function
PlCheckFacingWall_asm:
    push {r0, lr}
    mov r0, r10
    bl PlCheckFacingWall
    cmp r0, #1
    pop {r0, pc}
    .size PlCheckFacingWall_asm, . - PlCheckFacingWall_asm

; Not equal: the player (r0, PlayerData r1) pushes against a wall.
    .global PlCheckPushingWallCore
    .type PlCheckPushingWallCore, @function
PlCheckPushingWallCore:
    push {r0, lr}
    bl PlIsPushingWall
    b resultInFlag
    .size PlCheckPushingWallCore, . - PlCheckPushingWallCore

; Not equal: the player r1 can grip the object r2.
    .global gba_L_02089540
    .type gba_L_02089540, @function
gba_L_02089540:
    push {r0, lr}
    add r0, r1, #0
    add r1, r2, #0
    bl PlIsObjectInReach
resultInFlag:
    cmp r0, #0
    pop {r0, pc}
    .size gba_L_02089540, . - gba_L_02089540

; r1 = object in front of the player r1, not equal; equal if there is none.
    .global gba_L_0208955c
    .type gba_L_0208955c, @function
gba_L_0208955c:
    push {r0, lr}
    add r0, r1, #0
    bl PlTakeCarryEntity
resultInR1:
    add r1, r0, #0
    pop {r0, pc}
    .size gba_L_0208955c, . - gba_L_0208955c

; r1 = player in front of the player r1 that can be lifted, not equal; equal if there is none.
    .global gba_L_020895b4
    .type gba_L_020895b4, @function
gba_L_020895b4:
    push {r0, lr}
    add r0, r1, #0
    bl PlFindPlayerToLift
    b resultInR1
    .size gba_L_020895b4, . - gba_L_020895b4

; r1 = object with objId 4 in front, not equal; equal if there is none.
    .global gba_L_0208975c
    .type gba_L_0208975c, @function
gba_L_0208975c:
    push {r0, lr}
    mov r0, r10
    bl PlFindObjectToLift
    b resultInR1
    .size gba_L_0208975c, . - gba_L_0208975c

; Not equal: the player cannot lift now.
    .global gba_L_020897ac
    .type gba_L_020897ac, @function
gba_L_020897ac:
    push {r0, lr}
    mov r0, r10
    bl PlIsLiftBlocked
    b resultInFlag
    .size gba_L_020897ac, . - gba_L_020897ac

; r1 = entity and r3 = number of the next player in front, from number r3 down, not equal. Equal and r3 = -1 if there is none.
    .global PlFindPlayerInFront_asm
    .type PlFindPlayerInFront_asm, @function
PlFindPlayerInFront_asm:
    mov r3, #3
    .size PlFindPlayerInFront_asm, . - PlFindPlayerInFront_asm
    .global PlFindNextPlayerInFront_asm
    .type PlFindNextPlayerInFront_asm, @function
PlFindNextPlayerInFront_asm:
    push {r0, lr}
    bl PlFindNextPlayerInFront
    add r3, r0, #0
    add r2, r0, #0
    bmi noPlayer
    bl PlGetWorkByNo ; r1 = PlayerData of number r2, keeps r3
    ldr r1, [r1, #0x28]
    cmp r1, #0
    pop {r0, pc}
noPlayer:
    cmp r0, r0
    pop {r0, pc}
    .size PlFindNextPlayerInFront_asm, . - PlFindNextPlayerInFront_asm

; ---- Actions ----

; Runs the action r2 and returns from the routine that jumped or called here: the top of the stack is the return address of that one.
    .global gba_L_02089978
    .type gba_L_02089978, @function
gba_L_02089978:
    push {r0}
    bl PlRunNewState
    pop {r0, pc}
    .size gba_L_02089978, . - gba_L_02089978

; These five return from the routine that called them when a new state has run (the C++ returns TRUE). Otherwise r1 = PlayerData.
    .global PlCheckNewState_asm
    .type PlCheckNewState_asm, @function
PlCheckNewState_asm:
    push {r0, lr}
    bl PlCheckNewState
    b leaveIfTrue
    .size PlCheckNewState_asm, . - PlCheckNewState_asm

    .global PlRunFloorHandler_asm
    .type PlRunFloorHandler_asm, @function
PlRunFloorHandler_asm:
    push {r0, lr}
    bl PlRunFloorHandler
    b leaveIfTrue
    .size PlRunFloorHandler_asm, . - PlRunFloorHandler_asm

    .global PlCheckLedgeJump_asm
    .type PlCheckLedgeJump_asm, @function
PlCheckLedgeJump_asm:
    push {r0, lr}
    bl PlCheckLedgeJump
    b leaveIfTrue
    .size PlCheckLedgeJump_asm, . - PlCheckLedgeJump_asm

; A floor handler: gets jumped to, its return address is on the stack already.
    .global PlFloorHole_asm
    .type PlFloorHole_asm, @function
PlFloorHole_asm:
    push {r0}
    bl PlFloorHole
    b leaveIfTrue
    .size PlFloorHole_asm, . - PlFloorHole_asm

    .global PlUpdateBootsDash_asm
    .type PlUpdateBootsDash_asm, @function
PlUpdateBootsDash_asm:
    push {r0, lr}
    bl PlUpdateBootsDash
leaveIfTrue:
    cmp r0, #0
    pop {r0}
    bne leave
    bl PlGetWork
    pop {pc}
leave:
    add sp, #4
    pop {pc}
    .size PlUpdateBootsDash_asm, . - PlUpdateBootsDash_asm

; BOOL callFloorHandler(Entity *e, PlayerData *player, int prevCell, int floorType, VoidFunc handler): a handler ends with pop {pc}, or
; throws that return address away and pops the next one after a new state has run. Saves what the handlers change.
    .global callFloorHandler
    .type callFloorHandler, @function
callFloorHandler:
    push {r4, r5, r6, r7, lr}
    mov r4, r9
    mov r5, r10
    push {r4, r5}
    ldr r4, [sp, #0x1c]
    ldr r5, handlerStayedAddress
    ldr r6, handlerLeftAddress
    push {r5, r6}
    bx r4
handlerStayed:
    add sp, #4
    mov r0, #0
    b handlerDone
handlerLeft:
    mov r0, #1
handlerDone:
    pop {r4, r5}
    mov r9, r4
    mov r10, r5
    pop {r4, r5, r6, r7, pc}
    .align 2
handlerStayedAddress:
    .word handlerStayed
handlerLeftAddress:
    .word handlerLeft
    .size callFloorHandler, . - callFloorHandler

; These three keep r1 and r3.
    .global PlSetNormalAction_asm
    .type PlSetNormalAction_asm, @function
PlSetNormalAction_asm:
    push {r0, r1, r3, lr}
    bl PlSetNormalAction
    pop {r0, r1, r3, pc}
    .size PlSetNormalAction_asm, . - PlSetNormalAction_asm

    .global PlSetRideAction_asm
    .type PlSetRideAction_asm, @function
PlSetRideAction_asm:
    push {r0, r1, r3, lr}
    bl PlSetRideAction
    pop {r0, r1, r3, pc}
    .size PlSetRideAction_asm, . - PlSetRideAction_asm

    .global PlNextSubAction_asm
    .type PlNextSubAction_asm, @function
PlNextSubAction_asm:
    push {r0, r1, r3, lr}
    bl PlNextSubAction
    pop {r0, r1, r3, pc}
    .size PlNextSubAction_asm, . - PlNextSubAction_asm

; PlClearHeldObject(r1), keeps r0 and r1.
    .global PlClearHeldObjectCore
    .type PlClearHeldObjectCore, @function
PlClearHeldObjectCore:
    push {r0, r1, lr}
    add r0, r1, #0
    bl PlClearHeldObject
    pop {r0, r1, pc}
    .size PlClearHeldObjectCore, . - PlClearHeldObjectCore

; PlStopMoveThisFrame(r1), not equal: PlCheckDeath returns that to its callers, with r1 and r2 as they were.
    .global PlStopMoveThisFrame_asm
    .type PlStopMoveThisFrame_asm, @function
PlStopMoveThisFrame_asm:
    push {r0, r1, r2, lr}
    add r0, r1, #0
    bl PlStopMoveThisFrame
    mov r3, #1
    pop {r0, r1, r2, pc}
    .size PlStopMoveThisFrame_asm, . - PlStopMoveThisFrame_asm

    .global PlResetToNormalCore
    .type PlResetToNormalCore, @function
PlResetToNormalCore:
    push {r0, lr}
    bl _Z15PlResetToNormalP9OBJ_WORK_
    pop {r0, pc}
    .size PlResetToNormalCore, . - PlResetToNormalCore

    .global PlMoveStep_asm
    .type PlMoveStep_asm, @function
PlMoveStep_asm:
    push {r0, lr}
    bl PlMoveStep
    pop {r0, pc}
    .size PlMoveStep_asm, . - PlMoveStep_asm

    .global PlUpdateKnockback_asm
    .type PlUpdateKnockback_asm, @function
PlUpdateKnockback_asm:
    push {r0, lr}
    bl PlUpdateKnockback
    pop {r0, pc}
    .size PlUpdateKnockback_asm, . - PlUpdateKnockback_asm

    .global PlUpdateAnimation_asm
    .type PlUpdateAnimation_asm, @function
PlUpdateAnimation_asm:
    push {r0, lr}
    bl PlUpdateAnimation
    pop {r0, pc}
    .size PlUpdateAnimation_asm, . - PlUpdateAnimation_asm

    .global PlReadInputDirection_asm
    .type PlReadInputDirection_asm, @function
PlReadInputDirection_asm:
    push {r0, lr}
    bl PlReadInputDirection
    pop {r0, pc}
    .size PlReadInputDirection_asm, . - PlReadInputDirection_asm

    .global PlCheckJumpToUpperFloor_asm
    .type PlCheckJumpToUpperFloor_asm, @function
PlCheckJumpToUpperFloor_asm:
    push {r0, lr}
    mov r0, r10
    bl PlCheckJumpToUpperFloor
    pop {r0, pc}
    .size PlCheckJumpToUpperFloor_asm, . - PlCheckJumpToUpperFloor_asm

; void PlSetStandMotion(Entity *e) for C++: the routine of gba_misc.s changes r4.
    .global PlSetStandMotion
    .type PlSetStandMotion, @function
PlSetStandMotion:
    push {r4, lr}
    bl PlSetStandMotion_asm
    pop {r4, pc}
    .size PlSetStandMotion, . - PlSetStandMotion

; ---- Tables and cells ----

; r3 = value of the key r0 in the list of pairs r1, not equal. Equal and r3 = 0 if it is not there.
    .global SearchPairList
    .type SearchPairList, @function
SearchPairList:
    push {r0, lr}
    bl FindPair
    add r3, r0, #0
    beq notInList
    ldrh r3, [r0, #2] ; the flags stay: not equal, also for the value 0
notInList:
    pop {r0, pc}
    .size SearchPairList, . - SearchPairList

; int CheckHitCellAtEntity(Entity *e, int kind), int CheckHitCell(Entity *e, int mode, u16 x, u16 y): the routines of gba_misc.s answer
; with the zero flag and keep r4 to r7.
    .global CheckHitCellAtEntity
    .type CheckHitCellAtEntity, @function
CheckHitCellAtEntity:
    push {lr}
    bl HitCellAtEntity
    b hitResult
    .size CheckHitCellAtEntity, . - CheckHitCellAtEntity

    .global _Z12CheckHitCellP9OBJ_WORK_itt
    .type _Z12CheckHitCellP9OBJ_WORK_itt, @function
_Z12CheckHitCellP9OBJ_WORK_itt:
    push {lr}
    bl HitCell
hitResult:
    beq notHit
    mov r0, #1
    pop {pc}
notHit:
    mov r0, #0
    pop {pc}
    .size _Z12CheckHitCellP9OBJ_WORK_itt, . - _Z12CheckHitCellP9OBJ_WORK_itt
