#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"
#include "actor/object/set3e.h"

// Actor set3e: an object that sits on one map cell and slides away when the cell is set to a direction kind.

typedef struct Vars_Set3e {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 rewId;
} Vars_Set3e;

void set3e_init(Entity *e);
void set3e_wait(Entity *e);
void set3e_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set3e_anim[] = {0, 255, 0, 0x80};

// (dx, dy) of the four directions, indexed by direction >> 2
static const s8 set3e_dirOffsets[] = {0, -16, 16, 0, 0, 16, -16, 0};
extern const u8 *const set3e_anims[] = {set3e_anim};

static const EntityFunc set3e_actions[] = {set3e_init, set3e_wait, set3e_move}; // indexed by e->action
static const u8 set3e_hitbox[] = {0, 0, 6, 3, 3, 6, 6, 6}; // hitbox of the set3e actor

// Runs the handler of the current action.
void Set3e(Entity *e) {
    set3e_actions[e->action](e);
}

// set3e_init, 0x0205d9f0: saves the cell kind under the actor and marks the cell 0x400e with attribute 0x1d. The ROM
// computes the cell index twice, x term first.
void set3e_init(Entity *e) {
    BG_BUFF_ *background;
    s32 cell;
    s32 dx;
    s32 dy;

    e->action = 1;
    e->spriteIndex = 0xb;
    e->tileLo = 0xe0;
    e->hitbox = set3e_hitbox;
    e->spriteSettings.tileHi = 2;
    e->spriteSettings.draw = 1;
    ResolveCollisionLayer(e);
    e->speed = 0x180;
    background = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    VARS(Vars_Set3e, e)->rewId = GetCellKindAtEntity(e);
    dy = e->y.HALF.HI - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (dx >> 4) | ((dy >> 4) << 6);
    background->screen[cell] = 0x400e;
    dy = e->y.HALF.HI - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (dx >> 4) | ((dy >> 4) << 6);
    background->attr[cell] = 0x1d;
    InitAnimationForceUpdate(e, 0);
}

typedef struct Vars_Set3eWait {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 rewId; // first argument of RewCell
} Vars_Set3eWait;

extern const u8 pot_moveCheckTable[];

// Waits for its cell to become 0x400f to 0x4012 (a direction). If the way there is free it restores the cell and starts
// to slide, else it marks the cell 0x400e again.
void set3e_wait(Entity *e) {
    s32 code = GetCellKindAtEntity(e);
    s32 index;
    s32 x;
    s32 y;
    s32 cell;

    if (code == 0x4002) {
        return;
    }
    switch (code) {
    case 0x400f:
    case 0x4010:
    case 0x4011:
    case 0x4012:
        index = code - 0x400f;
        e->direction = index << 3;
        e->animationState = index;
        x = e->x.HALF.HI + set3e_dirOffsets[(u8)e->direction >> 2];
        y = e->y.HALF.HI + set3e_dirOffsets[((u8)e->direction >> 2) + 1];
        if (CheckPointBlocked(e, pot_moveCheckTable, x, y) == 0) {
            cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
            RewCell(VARS(Vars_Set3eWait, e)->rewId, (u16)cell, e->layer);
            e->action = e->action + 1;
            EnqueueSFX(0x22c);
        } else {
            u16 *bg = (u16 *)GetBgBuffAdrs(e->layer);
            cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
            (bg + cell)[2] = 0x400e;
        }
        break;
    }
}

// Slides, speeding up to 0x300, while on act tile 0x22; on any other tile it ends in an effect and is removed.
void set3e_move(Entity *e) {
    u8 code;

    if (e->speed < 0x300) {
        e->speed += 0x10;
    }
    LinearMoveUpdate(e);
    code = GetActTileAtEntity(e);
    if (code == 0x22) {
        return;
    }
    if (code == 0x43) {
        EffectSet(e, 0, 0);
        PutObjWork(e);
        return;
    }
    EffectSet(e, 4, 0);
    PutObjWork(e);
}
