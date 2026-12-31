#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em20.h"
#include "types.h"
#include "actor/enemy/em20_6.h"
#include "actor/enemy/em20_getdir.h"
#include "actor/enemy/kamen.h"
#include "actor/enemy/em20_7.h"
#include "actor/enemy/kamen_init.h"
#include "engine/entity.h"
#include "engine/map_state.h"
#include "actor/enemy/dush_check.h"
#include "engine/player.h"
#include "actor/enemy/em20_magne.h"

// Actor em20: type 0 wears a mask and charges at a player in line; a magnet can pull at the mask. The other type is the
// mask (kamen) that flies off.

void em20_init(Entity *e);
void em20_setdir(Entity *e);
void em20_dushInit(Entity *e);
void em20_dush(Entity *e);
void em20_stop(Entity *e);
void em20_hanekaeri(Entity *e);
void em20_atafutaInit(Entity *e);
void em20_atafuta(Entity *e);
void em20_normal(Entity *e);
void em20_knockback(Entity *e);
void kamen_move(Entity *e);
void kamen_tenmetsu(Entity *e);

// 4 signed offsets per animation frame: x, y, x, y (dust positions)
static const s8 em20_dushOffsetTable[] = {-3, -6, 3, -6, 8, -1, 8, 5, -3, 10, 3, 10, -8, -1, -8, 5};
static const s8 magneShakeOffsets[] = {-1, 1, 1, -1}; // sideways shake offsets (4 entries) while being pulled
// Index = e->action
static const EntityFunc em20_actionTable[] = {
    em20_init, em20_getdir, em20_setdir, em20_dushInit, em20_dush, em20_stop, em20_hanekaeri, em20_atafutaInit,
    em20_atafuta,
};
// Used by EnemyFunctionHandler (type 0)
static const EntityFunc em20_stateTable[] = {
    em20_normal, em20_knockback, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const EntityFunc kamen_actionTable[] = {kamen_init, kamen_move, kamen_tenmetsu}; // index = e->action (type != 0)

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em20_anim0[] = {8, 4, 0, 0, 9, 4, 0, 0, 10, 4, 0, 0, 11, 4, 0, 0x80, 0x10, 0};
static const u8 em20_anim1[] = {0, 4, 1, 0, 1, 4, 1, 0, 2, 4, 1, 0, 3, 4, 1, 0x80, 0x10, 0};
static const u8 em20_anim2[] = {4, 4, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0, 7, 4, 0, 0x80, 0x10, 0};
static const u8 em20_anim3[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0x80, 0x10, 0};
static const u8 em20_anim4[] = {20, 10, 0, 0, 21, 10, 0, 0, 22, 10, 0, 0, 23, 10, 0, 0x80, 0x10, 0};
static const u8 em20_anim5[] = {12, 10, 1, 0, 13, 10, 1, 0, 14, 10, 1, 0, 15, 10, 1, 0x80, 0x10, 0};
static const u8 em20_anim6[] = {16, 10, 0, 0, 17, 10, 0, 0, 18, 10, 0, 0, 19, 10, 0, 0x80, 0x10, 0};
static const u8 em20_anim7[] = {12, 10, 0, 0, 13, 10, 0, 0, 14, 10, 0, 0, 15, 10, 0, 0x80, 0x10, 0};
static const u8 em20_anim8[] = {25, 255, 0, 0x80};
static const u8 em20_anim9[] = {24, 255, 1, 0x80};
static const u8 em20_anim10[] = {26, 255, 0, 0x80};
static const u8 em20_anim11[] = {24, 255, 0, 0x80};

static const u8 em20_hitbox[] = {0, 2, 5, 2, 2, 5, 6, 6};
extern const u8 *const em20_anims[] = {
    em20_anim0, em20_anim1, em20_anim2, em20_anim3, em20_anim4, em20_anim5, em20_anim6, em20_anim7, em20_anim8,
    em20_anim9, em20_anim10, em20_anim11,
};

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
    CheckHitCell(e, 9, (u16)x, (u16)y);
    x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 2];
    y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 3];
    CheckHitCell(e, 9, (u16)x, (u16)y);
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
        CheckHitCell(e, 9, (u16)x, (u16)y);
        x = e->x.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 2];
        y = e->y.HALF.HI + em20_dushOffsetTable[e->animationState * 4 + 3];
        CheckHitCell(e, 9, (u16)x, (u16)y);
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

// Returns 1 when the cell three ahead is solid and CanHitCell does not pass it: time to brake.
int dushCheck(Entity *e) {
    u16 cell;
    s32 dy;
    s32 dx;
    const s8 *hitbox;

    hitbox = (const s8 *)e->hitbox;
    dy = (e->y.HALF.HI + hitbox[1]) - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (u16)(((const s16 *)cellDeltaTable)[e->direction >> 3] * 3) + (u16)((dx >> 4) | ((dy >> 4) << 6));
    if (CanHitCell(cell, e->layer, 9) == 0) {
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

// magneCheck (0x0203ef24): the magnet pull on a masked enemy. Starting at a random player, collects the direction of every
// player who stands in line with the enemy (within 12 pixels on x or y), shares its layer and faces it; opposite pulls cancel
// out. While the same direction keeps pulling, pullTimer counts up and shakes the enemy sideways; after 30 frames the enemy
// is knocked over (action 7, dust effect). Returns 1 while pulled in the stored direction, otherwise the number of pulls.
int magneCheck(Entity *e) {
    PlayerData *pw;      // playerWork[slot]
    u8 count;
    u8 slot;
    u8 dir;
    u8 j;
    Entity *player;
    u8 k;
    u8 pullDir[4];
    Entity *dust;
    u8 i;

    if (e->action == 0 || e->hitType == 6) {
        return 0;
    }
    slot = Random() % gameState.playerCount;
    pullDir[0] = pullDir[1] = pullDir[2] = pullDir[3] = 0xff;
    i = 0;
    count = 0;
    do {
        pw = &playerWork[slot];
        if ((pw->magnetFlags & ~0xd2) != 0) {
            player = pw->entity;
            if ((u16)(player->x.HALF.HI - e->x.HALF.HI + 0xc) <= 0x18 || (u16)(player->y.HALF.HI - e->y.HALF.HI + 0xc) <= 0x18) {
                if (((e->layer & player->layer) >> 14) != 0) {
                    dir = GetFacingDirection(e, player);
                    if ((pw->entity->animationState ^ 4) == ((dir + 4) & 0x18) >> 2) {
                        pullDir[count] = (dir + 4) & 0x18;
                        count++;
                    }
                }
            }
        }
        slot++;
        i++;
        if (slot >= gameState.playerCount) {
            slot = 0;
        }
    } while (i < gameState.playerCount);
    if (count != 0) {
        for (j = 0; j < count - 1; j++) {
            for (i = j + 1; i < count; i++) {
                if ((pullDir[j] ^ 0x10) == pullDir[i]) {
                    pullDir[j] = 0xff;
                    pullDir[i] = 0xff;
                    count -= 2;
                }
            }
        }
        if (count != 0) {
            if (VMAGNE(e)->pullDir != 0xff) {
                for (k = 0; k < 4; k++) {
                    if (VMAGNE(e)->pullDir == pullDir[k]) {
                        VMAGNE(e)->pullTimer++;
                        if (VMAGNE(e)->pullTimer > 0x1e) {
                            e->action = 7;
                            e->timer = 0x5a;
                            e->zVelocity = 0x18000;
                            e->hitType = 6;
                            InitAnimationForceUpdate(e, e->animationState + 4);
                            dust = GetEnemyWork(0x20);
                            if (dust != NULL) {
                                dust->type = 1;
                                dust->direction = pullDir[k];
                                ObjPosCopy(e, dust);
                            }
                        } else if (VMAGNE(e)->pullTimer & 1) {
                            e->x.HALF.HI += magneShakeOffsets[(VMAGNE(e)->pullTimer & 6) >> 1];
                        }
                        return 1;
                    }
                }
            }
            VMAGNE(e)->pullTimer = 0;
            i = 0;
            if (pullDir[0] == 0xff) {
                do {
                    i++;
                } while (pullDir[i] == 0xff);
            }
            VMAGNE(e)->pullDir = pullDir[i];
        }
    } else {
        VMAGNE(e)->pullDir = 0xff;
    }
    return count;
}
