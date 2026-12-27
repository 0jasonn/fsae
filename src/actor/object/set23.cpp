#include "engine/functions.h"
#include "engine/vgroup.h"
#include "game/frame_load.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set23.h"

// Actor set23: a switch that reacts to contact from one side. It sets an area mask bit (type2) and clears it again
// after a while when its timer is not 0.

// Dispatcher: runs the handler for the current action.
void Set23(Entity *e) {
    set23_stateTable[e->action](e);
}

// set23_init, 0x020661ac: sets up the actor. The upper three bits of type2 are the starting animation (below 4: the
// actor starts closed, state 3); the vgroup comes from the room of the current frame or, in the first five stages, from
// the stage.
void set23_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    e->statusFlags = 9;
    e->hurtType = 0x38;
    e->hitType = 1;
    e->hitbox = set23_hitbox;
    e->collisionMask = 0xaa;
    e->animationState = (e->type2 & 0xe0) >> 5;
    e->type2 &= 0x1f;
    if (e->animationState < 4) {
        e->action = 3;
        e->statusFlags |= 0x80;
    }
    VARS(Vars_Set23, e)->typeBits = ParseTypeBits(e->type);
    InitAnimationForceUpdate(e, e->animationState);
    if (gameState.stageNo >= 5) {
        GetVGroup(e, set23_valueTable[bgmIndexTable[gameState.stageNo][gameState.floorNo].frame->roomNo]);
    } else {
        GetVGroup(e, set23_kindTable[gameState.stageNo]);
    }
}

// Waits for the type bits to show up in the area mask, then advances.
void set23_wait(Entity *e) {
    if (VARS(Vars_Set23, e)->typeBits == (VARS(Vars_Set23, e)->typeBits & em12_typeMasks[e->areaIndex])) {
        e->action++;
    }
}

// Waits for the animation to end (frame bit 0x80), then switches to the opening state and sets the status flag.
void set23_wait2move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->statusFlags |= 0x80;
    e->animationState = e->animationState - 4;
    InitAnimationForceUpdate(e, e->animationState);
}

// Waits for a contact of kind 0x95 whose direction matches the side of the animation, then clears status bit 0x80, sets
// the area mask bit of type2, plays a sound and advances.
void set23_move(Entity *e) {
    if (e->contactFlags != 0x95) {
        return;
    }
    if (((((e->contactedEntity->direction + 4) & 0x18) >> 3)) != (e->animationState & 3)) {
        return;
    }
    e->action++;
    e->statusFlags &= 0x7f;
    em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
    EnqueueSFX(0x17);
}

// Animation step of the closing move. The timer comes from the wireless mode, or from the timer of the entity.
void set23_move2close(Entity *e) {
    u8 anim;

    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        VARS(Vars_Set23, e)->closeTimer = e->timer * 2;
    } else {
        if (e->timer != 0 && e->timer < 60) {
            VARS(Vars_Set23, e)->closeTimer = 0xb4;
        } else {
            VARS(Vars_Set23, e)->closeTimer = e->timer * 3;
        }
    }
    anim = e->animationState + 4;
    InitAnimationForceUpdate(e, anim);
}

// Counts the close timer down, then clears the area mask bit of the type and advances.
void set23_close(Entity *e) {
    if (e->timer == 0) {
        return;
    }
    if (--VARS(Vars_Set23, e)->closeTimer != 0) {
        return;
    }
    e->action++;
    em12_typeMasks[e->areaIndex] &= ~flagBits[e->type2];
}

// Waits for the animation to end, then goes back three actions to set23_move and sets status bit 0x80.
void set23_close2open(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action -= 3;
    e->statusFlags |= 0x80;
    InitAnimationForceUpdate(e, e->animationState);
}
