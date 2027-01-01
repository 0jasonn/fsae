#include "engine/functions.h"
#include "global.h"
#include "actor/object/set44.h"
#include "game/frame_load.h"
#include "actor/object/nemoto_3.h"

// Actor set44: a block on one map cell that slides one step when its cell is set to a direction kind. It goes back if
// the new place is taken. The file also holds the cell helpers nemoto_writecell and nemoto_rewritecell.

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set44_anim0[] = {0, 255, 0, 0x80, 4, 0};

// Vgroup ids per roomNo of the frame, from stage 5 on
static const u16 set44_vgroupsByRoom[] = {88, 48, 89, 81, 48, 48, 48, 48, 48, 48, 48, 48, 89, 81, 88};
extern const u8 *const set44_anims[] = {set44_anim0};

static const EntityFunc set44_actions[] = {set44_init, set44_wait, set44_move, set44_reset}; // indexed by action
static const u8 set44_hitbox[] = {0, 0xff, 0, 0, 0, 0, 5, 5}; // copied into e->hitbox
// (x, y) that moves the block back, indexed by direction >> 2
static const s16 set44_backOffsets[] = {0, 16, -16, 0, 0, -16, 16, 0};
static const u16 set44_vgroupsByStage[] = {48, 81, 88, 89, 48, 48, 48}; // vgroup ids per stage

// Runs the handler of the current action.
void Set44(Entity *e) {
    set44_actions[e->action](e);
}

// Removes itself for the player counts that type2 excludes, else puts the block on its cell and loads its graphics.
void set44_init(Entity *e) {
    if (e->type2 & flagBits[gameState.playerCount - 1]) {
        PutObjWork(e);
        return;
    }
    e->action = 1;
    e->speed = 0x80;
    e->spriteSettings.draw = 1;
    e->hitbox = set44_hitbox;
    nemoto_writecell(e);
    InitAnimationForceUpdate(e, 0);
    if (gameState.stageNo >= 5) {
        GetVGroup(e, set44_vgroupsByRoom[bgmIndexTable[gameState.stageNo][gameState.floorNo].frame->roomNo]);
    } else {
        GetVGroup(e, set44_vgroupsByStage[gameState.stageNo]);
    }
}

// Waits for its cell to change from 0x4009: kinds 0x400a to 0x400d start a 32-frame slide in that direction, any other
// kind destroys the block.
void set44_wait(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);
    int cellResult;
    int index;

    if (HandleTileHazard(e) != 0) {
        return;
    }
    cellResult = GetCellKind(v->cell, e->layer);
    if (cellResult == 0x4009) {
        return;
    }
    index = cellResult - 0x400a;
    if ((u16)index <= 3) {
        e->direction = (index & 3) << 3;
        e->action = 2;
        e->timer = 0x20;
        EnqueueSFX(0x15);
        nemoto_rewritecell(e);
        cellResult = GetCellKind((u16)(v->cell + cellDeltaTable[e->direction >> 3]), e->layer);
        if (cellResult == 0x148 || cellResult == 0x14a) {
            e->z.HALF.HI = -2;
        }
        return;
    }
    {
        Entity *found = GetSetWork(0xf, 4, 0);
        if (found != NULL) {
            ObjPosCopy(e, found);
        }
    }
    PutObjWork(e);
}

// Slides and hits the players in its way. At the end of the step it settles there if the place is free, else it is
// moved back and blinks (set44_reset).
void set44_move(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);
    int hitMask;

    MoveDir(e);
    hitMask = PushOutPlayersStrict(e);
    if (hitMask != 0) {
        if (hitMask & 1) {
            playerWork[0].entity->contactFlags = 0xb8;
            PlClearHeldObject(&playerWork[0]);
        }
        if (hitMask & 2) {
            playerWork[1].entity->contactFlags = 0xb8;
            PlClearHeldObject(&playerWork[1]);
        }
        if (hitMask & 4) {
            playerWork[2].entity->contactFlags = 0xb8;
            PlClearHeldObject(&playerWork[2]);
        }
        if (hitMask & 8) {
            playerWork[3].entity->contactFlags = 0xb8;
            PlClearHeldObject(&playerWork[3]);
        }
    }

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (HandleTileHazard(e) != 0) {
        return;
    }
    e->z.HALF.HI = 0;
    if (GetCollisionDataAtEntity(e) != 0) {
        Entity *found = GetSetWork(0xf, 4, 0);
        if (found != NULL) {
            ObjPosCopy(e, found);
        }
        e->spriteSettings.draw = 0;
        e->x.HALF.HI += set44_backOffsets[e->direction >> 2];
        e->y.HALF.HI += set44_backOffsets[(e->direction >> 2) + 1];
        nemoto_writecell(e);
        SetTileIndex(0, v->cell, e->layer);
        e->action = 3;
        e->timer = 0x3c;
    } else {
        e->action = 1;
        nemoto_writecell(e);
    }
}

// Blinks until the timer ends, then shows the block and marks its cell 0x4009 again.
void set44_reset(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    e->timer--;
    if (e->timer != 0) {
        e->spriteSettings.draw ^= 1;
        return;
    }
    e->spriteSettings.draw = 1;
    e->action = 1;
    SetTileIndex(0x4009, v->cell, e->layer);
}

// Saves the tile and collision of the cell under the actor, then marks it (tile 0x4009, collision 0xf).
void nemoto_writecell(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    v->cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    v->cellValue = GetTileIndex(v->cell, e->layer);
    v->cellFlag = GetCollisionData(v->cell, e->layer);
    SetTileIndex(0x4009, v->cell, e->layer);
    SetCollisionData(0xf, v->cell, e->layer);
}

// Puts the saved tile and collision of the cell back.
void nemoto_rewritecell(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    SetTileIndex(v->cellValue, v->cell, e->layer);
    SetCollisionData(v->cellFlag, v->cell, e->layer);
}
