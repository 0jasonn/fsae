#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/entity.h"
#include "actor/object/set57.h"
#include "game/demo_event_flags.h"

#include "engine/em12_type_masks.h"

// Demo Link and Set57 (module kenfuri): the end of the sword swing sequence (kenfuri = sword swing), the four Links
// merging back (link_union) and the set object 0x57. The other states of the sequence are in link.cpp.

extern const u16 union_moveBounds[]; // ObjAnimMoveSet bounds (union_moveBounds)
extern const EntityFunc union_subActions[]; // indexed by e->subAction (union_subActions)

// Last kenfuri state: walks on, turns downward when timer runs out and is removed below the bottom of the screen.
void kenfuri_start(Entity *e) {
    UpdateAnimationLoadGfx(e, e->spriteIndex);
    MoveDir(e);
    if (e->timer != 0) {
        e->timer--;
        if (e->timer == 0) {
            e->animationState = 4;
            e->direction = 0x10;
        }
    }
    if (e->y.HALF.HI > 0x13c) {
        PutObjWork(e);
    }
}

// Demo Link merging with the others: runs the handler of the current subaction.
void link_union(Entity *e) {
    union_subActions[e->subAction](e);
}

// Starts a move of 0x78 frames to union_moveBounds.
void union_init(Entity *e) {
    ObjAnimMoveSet(e, union_moveBounds, 0x78);
    e->timer = 0x78;
    e->subAction++;
}

// Moves for 0x78 frames; then type 0 takes the palette of the ending player and waits 0x3c frames, the other types are
// removed.
void union_move(Entity *e) {
    e->spriteSettings.draw = 1;
    ObjAnimMoveLine(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->subAction++;
    e->timer = 0x3c;
    if (e->type == 0) {
        e->spriteSettings.draw = 1;
        e->spriteSettings.palette = (gameState.endingPlayer + 7) & 0xf;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        SoundReq(0x208);
    } else {
        PutObjWork(e);
    }
}

// After the wait sets bit 3 of the flags of area 0 and puts the player of e->type back to standing (state 2).
void union_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    em12_typeMasks[0] |= 8;
    playerWork[e->type].state = 2;
}

// Set object 0x57: runs the handler of the current action.
void Set57(Entity *e) {
    set57_actions[e->action](e);
}
