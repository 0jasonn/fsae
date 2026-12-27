#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em20.h"
#include "types.h"
#include "actor/enemy/em20_6.h"
#include "actor/enemy/em20_getdir.h"
#include "actor/enemy/kamen.h"
#include "actor/enemy/em20_7.h"
#include "actor/enemy/kamen_init.h"
#include "actor/enemy/attset.h"
#include "actor/enemy/dush_check.h"

// Actor em20: type 0 wears a mask and charges at a player in line; a magnet can pull at the mask. The other type is the
// mask (kamen) that flies off.

// Per-frame update: type 0 runs the handler for its condition, the mask runs its own action.
void Em20(Entity *e) {
    if (e->type == 0) {
        EnemyFunctionHandler(e, em20_stateTable);
    } else {
        kamen_actionTable[e->action](e);
    }
}

// Normal condition: the magnet pull (magneCheck); while there is none, the current action.
void em20_normal(Entity *e) {
    if (magneCheck(e) != 0) {
        return;
    }
    em20_actionTable[e->action](e);
}

// Knockback: passes the entity to the generic knockback with the em20 table.
void em20_knockback(Entity *e) {
    GenericKnockback(e, em20_stateTable);
}

// Sets up picture and hitbox and picks one of the four main directions.
void em20_init(Entity *e) {
    s32 dir;
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em20_hitbox;
    VARS(Vars_em20, e)->phase = Random();
    VARS(Vars_em20, e)->lastDirection = 0xff;
    dir = Random() & 0x18;
    e->direction = dir;
    e->animationState = dir >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}

// After the pause: a player in line makes it face them; else it may turn to a new random direction.
void em20_getdir(Entity *e) {
    u32 bits;
    int newDir;

    if (e->timer == 0) {
        bits = CheckPlayerInLine(e, 0x10);
        if ((bits & 0x80) != 0) {
            e->action = 2;
            e->direction = bits & 0x18;
            e->animationState = e->direction >> 3;
            InitAnimationForceUpdate(e, e->animationState);
            return;
        }
        newDir = Random() & 0x18;
        if ((u8)newDir == e->direction) {
            return;
        }
        e->action = 2;
        e->direction = newDir;
        e->animationState = e->direction >> 3;
        InitAnimationForceUpdate(e, e->animationState);
    } else {
        e->timer--;
    }
}

// Prepares a charge if the four cells ahead are free, else pauses again.
void em20_setdir(Entity *e) {
    if (dushInitCheck(e) != 0) {
        e->action = 3;
        e->timer = 0x1e;
        return;
    }
    e->action = 1;
    e->timer = (Random() & 0xf) + 0xf;
}

// Paws the ground for 30 frames with dust, then charges at speed 0x300.
void em20_dushInit(Entity *e) {
    UpdateAnimationSingleFrame(e);
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->action = 4;
        e->speed = 0x300;
        return;
    }
    kamen_kemuriSet(e);
}

// Charges, hitting the cells ahead. Running into a wall shakes the screen and bounces it back; a wall 3 cells ahead
// makes it brake.
void em20_dush(Entity *e) {
    s32 x;
    s32 y;
    if (ProcessMovement2(e) == 0) {
        e->action = 6;
        e->speed = 0xe0;
        e->direction ^= 0x10;
        e->zVelocity = 0x18000;
        YureSet(8, 0);
        return;
    }
    UpdateAnimationSingleFrame(e);
    x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4];
    y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 1];
    func_02089e34(e, 9, (u16)x, (u16)y);
    x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 2];
    y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 3];
    func_02089e34(e, 9, (u16)x, (u16)y);
    if (dushCheck(e) != 0) {
        e->action = 5;
    }
}

// Brakes until it stands, still hitting the cells ahead while it is fast.
void em20_stop(Entity *e) {
    s32 x;
    s32 y;
    e->speed -= 0x20;
    if (e->speed >= 0x100) {
        x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4];
        y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 1];
        func_02089e34(e, 9, (u16)x, (u16)y);
        x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 2];
        y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 3];
        func_02089e34(e, 9, (u16)x, (u16)y);
    }
    if (e->speed <= 0) {
        e->action = 1;
        e->timer = 0x10;
        return;
    }
    ProcessMovement2(e);
    kamen_kemuriSet(e);
}

// Bounces back (hanekaeri) until it is at rest.
void em20_hanekaeri(Entity *e) {
    ProcessMovement2(e);
    if (GravityUpdate(e, 0x1800) == 0) {
        e->action = 1;
        e->timer = 0x1e;
    }
}

// Panic (atafuta) start: turns about every 32 frames while timer runs, then lands and starts to run (action 8).
void em20_atafutaInit(Entity *e) {
    if (e->timer != 0) {
        if ((e->timer & 0x1f) == 0) {
            e->animationState ^= 2;
            e->direction = e->animationState << 3;
            InitAnimationForceUpdate(e, e->animationState + 4);
        }
        e->timer--;
    } else {
        if (UpdateGravity(e, 0x1c00) != 0) {
            return;
        }
        e->action = 8;
        e->timer = 0x1e;
        e->speed = 0x120;
    }
}

// Every 0x1e frames picks a new random facing direction and restarts the animation when the facing changed.
void em20_atafuta(Entity *e) {
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->timer = 0x1e;
    e->direction = Random() & 0x18;
    if (e->direction >> 3 == e->animationState) {
        return;
    }
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState + 4);
}

// Sets up the flying mask: no hits, thrown up and moving in its direction.
void kamen_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 4;
    e->statusFlags = 0;
    e->speed = 0x100;
    e->zVelocity = 0x12000;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

// Flies until it comes to rest.
void kamen_move(Entity *e) {
    MoveDir(e);
    if (GravityUpdate(e, 0x1800) == 0) {
        e->action = 2;
        e->timer = 0x1e;
    }
}

// Blinks (tenmetsu) for 30 frames, then is removed.
void kamen_tenmetsu(Entity *e) {
    e->spriteSettings.draw ^= 1;
    e->timer--;
    if (e->timer == 0) {
        PutObjWork(e);
    }
}

// dushInitCheck (0x0203ed84): 1 when none of the four cells ahead is blocked.
int dushInitCheck(Entity *e) {
    u16 cell;
    u16 i;
    s32 dy;
    s32 dx;
    const s8 *hitbox;

    hitbox = (const s8 *)e->hitbox;
    dy = (e->y.HALF.HI + hitbox[1]) - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (u16)((dx >> 4) | ((dy >> 4) << 6));
    for (i = 0; i < 4; i++) {
        if (GetCollisionData(cell, e->layer)) {
            return 0;
        }
        cell = (u16)(cell + ((const u16 *)cellDeltaTable)[e->direction >> 3]);
    }
    return 1;
}

// Returns 1 when the cell three ahead is solid and func_02084f2c does not pass it: time to brake.
int dushCheck(Entity *e) {
    u16 cell;
    s32 dy;
    s32 dx;
    const s8 *hitbox;

    hitbox = (const s8 *)e->hitbox;
    dy = (e->y.HALF.HI + hitbox[1]) - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (u16)(((const s16 *)cellDeltaTable)[e->direction >> 3] * 3) + (u16)((dx >> 4) | ((dy >> 4) << 6));
    if (func_02084f2c(cell, e->layer, 9) == 0) {
        if (GetCollisionData(cell, e->layer) != 0) {
            return 1;
        }
    }
    return 0;
}

// Spawns a puff of dust (kemuri) every 8 frames.
void kamen_kemuriSet(Entity *e) {
    V_KAMEN(e)->kemuriTimer--;
    if ((V_KAMEN(e)->kemuriTimer & 0x7) != 0) {
        return;
    }
    Entity *puff = GetSetWork(0xf, 0x11, 0);
    if (puff != 0) {
        ObjPosCopyOfs32(e, puff, 0, 0x10000);
    }
}
