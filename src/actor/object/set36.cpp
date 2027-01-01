#include "engine/functions.h"
#include "global.h"
#include "actor/object/set36.h"
#include "actor/object/set36_actions.h"

// Actor set36: a target cell of the map. When the cell turns into kind 0x4008 (a set3c object was rolled onto it), it
// drops rupees for a while.

void set36_move(Entity *e);
void setrupee(Entity *e);

// Rupee type per random roll (0xff: none)
static const u8 set36_rupeeKinds[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 0xff, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 6, 6,
};
static const s8 set36_rupeeOffsets[] = {0, 8, -8, 0, 0, -8, 8, 0}; // (x, y) in pixels of the rupee per type
static const EntityFunc set36_actions[] = {set36_init, set36_move, set36_fever}; // indexed by action
// Added to the direction, picked by Random() & 7
static const s8 set36_rupeeDirections[] = {-4, -3, -2, -1, 1, 2, 3, 4};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set36_anim0[] = {0, 8, 0, 0, 1, 8, 0, 0, 2, 8, 0, 0, 3, 8, 0, 0, 4, 8, 0, 0x80, 0x14, 0};
static const u8 set36_anim1[] = {5, 8, 1, 0, 6, 8, 1, 0, 7, 8, 1, 0, 8, 8, 1, 0, 9, 8, 1, 0x80, 0x14, 0};
static const u8 set36_anim2[] = {0, 8, 2, 0, 1, 8, 2, 0, 2, 8, 2, 0, 3, 8, 2, 0, 4, 8, 2, 0x80, 0x14, 0};
static const u8 set36_anim3[] = {5, 8, 0, 0, 6, 8, 0, 0, 7, 8, 0, 0, 8, 8, 0, 0, 9, 8, 0, 0x80, 0x14, 0};
extern const u8 *const set36_anims[] = {set36_anim0, set36_anim1, set36_anim2, set36_anim3};

// Set36, 0x0206b34c: runs the state function for the current action.
void Set36(Entity *e) {
    set36_actions[e->action](e);
}

// set36_init (0x0206b368): snaps the actor to the middle of its map cell, remembers the cell index and starts the
// animation of its type.
void set36_init(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    e->x.HALF.HI = (e->x.HALF.HI & 0x3f0) + 8;
    e->y.HALF.HI = (e->y.HALF.HI & 0x3f0) + 8;
    v->mapPos = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    SetTileIndex(0x4000, v->mapPos, e->layer);
    InitAnimationForceUpdate(e, e->type);
}

// set36_move, 0x0206b404: waits until the cell turns into kind 0x4008, then starts set36_fever for 60 frames.
void set36_move(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);
    if (GetCellKind(v->mapPos, e->layer) != 0x4008) {
        return;
    }
    SetTileIndex(0x4000, v->mapPos, e->layer);
    e->action = 2;
    v->repeatCount = 0;
    v->unk_7a = 0;
    v->timer = 0x3c;
    EnqueueSFX(0x98);
}

// set36_fever (0x0206b460): drops a rupee every 8 frames while the timer runs, then repeats the blink count.
void set36_fever(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);

    if (v->timer != 0) {
        v->timer--;
        if ((v->timer & 7) == 0) {
            setrupee(e);
        }
        UpdateAnimationSingleFrame(e);
        return;
    }
    if (v->repeatCount != 0) {
        v->repeatCount--;
        v->timer = 0x20;
        return;
    }
    // The ROM carries this second test of the same count (it can never be true after the first).
    if (v->repeatCount != 0) {
        v->repeatCount = 4;
        v->timer = 0x20;
        return;
    }
    e->action = 1;
    InitAnimationForceUpdate(e, e->type);
}

// Actor fields of the rupee-spawning actor.
typedef struct Vars_Rupee {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 spawnBits;   // grows by one bit per spawn attempt
    /* 79 */ u8 unk_79;
    /* 7a */ u8 spawnCount;  // number of spawn attempts, at most 3
} Vars_Rupee;

// Rolls a random entry of set36_rupeeKinds and creates that item beside e (offset and direction by e->type). An empty
// roll (0xff) creates nothing and makes later rolls use only the first 16 entries.
void setrupee(Entity *e) {
    Vars_Rupee *v = VARS(Vars_Rupee, e);
    u8 rupeeKind;
    Entity *found;
    if (v->spawnBits != 0) {
        rupeeKind = set36_rupeeKinds[Random() & 0xf];
    } else {
        rupeeKind = set36_rupeeKinds[Random() & 0x1f];
    }
    if (rupeeKind == 0xff) {
        if (v->spawnCount >= 3) {
            return;
        }
        v->spawnCount++;
        v->spawnBits = (v->spawnBits << 1) | 1;
        return;
    }
    found = GetSetWork(0, rupeeKind, 1);
    if (found == 0) {
        return;
    }
    ObjPosCopyOfs32(e, found, (s32)set36_rupeeOffsets[e->type * 2] << 16,
                    (s32)set36_rupeeOffsets[e->type * 2 + 1] << 16);
    found->direction = (((s8)set36_rupeeDirections[Random() & 7] + ((e->type ^ 2) << 3)) & 0x1f) | 0x80;
}
