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

// Actor em20: Em20, em20_normal, em20_knockback, em20_init, em20_getdir, em20_setdir, em20_dushInit, em20_dush,
// em20_stop, em20_hanekaeri, em20_atafutaInit, em20_atafuta, kamen_init, kamen_move, kamen_tenmetsu, dushInitCheck,
// dushCheck, kamen_kemuriSet.

void Em20(Entity *e) {
    if (e->type == 0) {
        EnemyFunctionHandler(e, em20_stateTable);
    } else {
        kamen_actionTable[e->action](e);
    }
}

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

void em20_init(Entity *e) {
    s32 dir;
    e->action = 1;
    e->spriteSettings.b0 = 1;
    e->unk_2e = 5;
    e->hitbox = em20_hitbox;
    VARS(Vars_em20, e)->phase = Random();
    VARS(Vars_em20, e)->lastDirection = 0xff;
    dir = Random() & 0x18;
    e->direction = dir;
    e->animationState = dir >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}

void em20_getdir(Entity *e) {
    u32 bits;
    int newDir;

    if (e->timer == 0) {
        bits = func_02084ac8(e, 0x10);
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

void em20_setdir(Entity *e) {
    if (dushInitCheck(e) != 0) {
        e->action = 3;
        e->timer = 0x1e;
        return;
    }
    e->action = 1;
    e->timer = (Random() & 0xf) + 0xf;
}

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

void em20_dush(Entity *e) {
    s32 x;
    s32 y;
    if (func_020847c8(e) == 0) {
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
    func_020847c8(e);
    kamen_kemuriSet(e);
}

void em20_hanekaeri(Entity *e) {
    func_020847c8(e);
    if (func_02086044(e, 0x1800) == 0) {
        e->action = 1;
        e->timer = 0x1e;
    }
}

// Waits for the fall to end (gravity 0x1c00), flipping the facing every 32 frames, then switches to action 8.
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
    func_020847a0(e);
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

void kamen_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.b0 = 1;
    e->unk_2e = 4;
    e->statusFlags = 0;
    e->speed = 0x100;
    e->zVelocity = 0x12000;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

void kamen_move(Entity *e) {
    MoveDir(e);
    if (func_02086044(e, 0x1800) == 0) {
        e->action = 2;
        e->timer = 0x1e;
    }
}

void kamen_tenmetsu(Entity *e) {
    e->spriteSettings.b0 ^= 1;
    e->timer--;
    if (e->timer == 0) {
        PutObjWork(e);
    }
}

extern const u8 cellDeltaTable[];

int func_02083d4c(u16 cell, u16 layer);                       // thumb helper, C++ linkage (_Z13func_02083d4ctt)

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
        if (func_02083d4c(cell, e->layer)) {
            return 0;
        }
        cell = (u16)(cell + ((const u16 *)cellDeltaTable)[e->direction >> 3]);
    }
    return 1;
}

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
        if (func_02083d4c(cell, e->layer) != 0) {
            return 1;
        }
    }
    return 0;
}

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
