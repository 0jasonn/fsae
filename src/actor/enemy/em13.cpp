#include "engine/functions.h"
#include "actor/enemy/em13.h"
#include "global.h"
#include "types.h"

// Actor em13, a wizzrobe: warps to a spot, waits for a player in range, appears, shoots and warps away again. The warp
// helpers (WizWarp*) are shared with em14 and em15.

void em13_normal(Entity *e);
void em13_damage(Entity *e);
void em13_stop(Entity *e);
void em13_init(Entity *e);
void em13_getnextpos(Entity *e);
void em13_search(Entity *e);
void em13_appear(Entity *e);
void em13_move(Entity *e);
void em13_attack(Entity *e);
void em13_vanish(Entity *e);
void em13_wait(Entity *e);

static const EntityFunc em13_stateTable[] = {em13_normal, em13_damage, KnockbackMove, EmDie, em13_stop, EnemyVanish};
static const u8 em13_hitbox[] = {0, 2, 0, 0, 0, 0, 5, 6};
static const s16 em13_randomCellOffsets[] = {
    -262, -258, -256, -253, -250, -196, -192, -191, -131, -129, -124, -70, -66, -63, -5, -4, 3, 5, 62, 66, 69, 123,
    127, 132, 190, 192, 194, 250, 253, 256, 260, 261,
};
static const s8 wizWarpOffsets[] = {1, -2, 3, -4, 5, -6, 7, -8, 9, -10, 11, -12, 13, -14, 15, -16};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em13_anim0[] = {4, 255, 0, 0x80};
static const u8 em13_anim1[] = {2, 255, 1, 0x80};
static const u8 em13_anim2[] = {0, 255, 0, 0x80};
static const u8 em13_anim3[] = {2, 255, 0, 0x80};
static const u8 em13_anim4[] = {5, 32, 0, 0, 4, 255, 0, 0x81, 4, 0};
static const u8 em13_anim5[] = {3, 32, 1, 0, 2, 255, 1, 0x81, 4, 0};
static const u8 em13_anim6[] = {1, 32, 0, 0, 0, 255, 0, 0x81, 4, 0};
static const u8 em13_anim7[] = {3, 32, 0, 0, 2, 255, 0, 0x81, 4, 0};
extern const u8 *const em13_anims[] = {
    em13_anim0, em13_anim1, em13_anim2, em13_anim3, em13_anim4, em13_anim5, em13_anim6, em13_anim7,
};

static const EntityFunc em13_actionTable[] = {
    em13_init, em13_getnextpos, em13_search, em13_appear, em13_move, em13_attack, em13_vanish, em13_wait,
};

// Per-frame update: clears unk_6b when entryFlag is 1, then runs the handler for the enemy's condition.
void Em13(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em13_stateTable);
}

// Normal condition: runs the handler of the current action.
void em13_normal(Entity *e) {
    em13_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em13_damage(Entity *e) {
    GenericKnockback(e, em13_stateTable);
}

// Stun handler: runs the shared stun code and puts the height back to 2 when the stun is over.
void em13_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

// em13_init (0x0203c27c): sets up a wizzrobe. An actor placed at the map origin asks for type 2; otherwise its position
// is converted into the cell base (cellX/cellY) plus the offset inside the cell (subX/subY) and the actor is put back in
// the middle of that cell. Then the wait time follows from the type and the first move is chosen.
void em13_init(Entity *e) {
    if (e->x.HALF.HI == 0 && e->y.HALF.HI == 0) {
        e->type2 = 2;
    } else {
        V(e)->cellX = ((e->x.HALF.HI & 0xfc0) >> 2) + mapState.originX + areaOrigins[e->areaIndex * 2];
        V(e)->subX = ((((u32)e->x.HALF.HI) << 26) >> 22) + 0x10;
        V(e)->cellY = ((e->y.HALF.HI & 0xfc0) >> 2) + mapState.originY + areaOriginsY[e->areaIndex * 2];
        V(e)->subY = ((((u32)e->y.HALF.HI) << 26) >> 22) + 0x10;
        e->x.HALF.HI = V(e)->cellX + (V(e)->subX >> 1);
        e->y.HALF.HI = V(e)->cellY + (V(e)->subY >> 1);
    }
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (e->type2 + 1) * 0x1e;
    e->groundFxOffsetY = 5;
    e->hitbox = em13_hitbox;
    nextMove(e);
}

// Once em13_getpos has found a spot, moves there (still hidden) and starts to watch for players.
void em13_getnextpos(Entity *e) {
    if (!em13_getpos(e)) {
        return;
    }
    e->action = 2;
    e->timer = 0x11;
    e->x.HALF.HI = V(e)->warpX;
    e->y.HALF.HI = V(e)->warpY;
    ResolveCollisionLayer(e);
}

// Waits up to 17 frames for a player in range and turns to them to appear; if none comes, looks for another spot.
void em13_search(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        Entity *child = FindTargetInRange(e, 0x60, 0x40);
        if (child == NULL) {
            return;
        }
        u8 facing = GetFacingDirection(e, child);
        s32 direction = (facing + 4) & 0x18;
        e->direction = direction;
        e->animationState = e->direction >> 3;
        e->action = 3;
        e->timer = 0x10;
        InitAnimationForceUpdate(e, e->animationState);
        SoundReqClipped(e, 0x5c);
    } else {
        e->action = 1;
    }
}

// Warp-in effect, then it can be hit and gets ready to shoot.
void em13_appear(Entity *e) {
    WizWarpAppear(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    e->statusFlags |= 0x80;
}

// After 16 frames shoots (tama 5 of its own type), retrying while no object is free.
void em13_move(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    Entity *tama = GetTamaWork(5);
    if (tama == NULL) {
        e->timer++;
        return;
    }
    tama->type = e->type;
    tama->direction = e->direction;
    tama->parent = e;
    e->child = tama;
    e->action = 5;
    e->timer = 0x3c;
    InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
}

// Waits 60 frames after the shot, then starts to warp away.
void em13_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

// Warp-out effect, then stays hidden for waitFrames.
void em13_vanish(Entity *e) {
    WizWarpVanish(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 7;
    V(e)->waitTimer = V(e)->waitFrames;
    e->spriteSettings.draw = 0;
}

// Waits while hidden, then chooses the next move.
void em13_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer != 0) {
        return;
    }
    nextMove(e);
}

// em13_getpos(OBJ_WORK_*): picks a warp destination cell near the actor's position from em13_randomCellOffsets.
// Returns TRUE and stores the warp home (warpX/warpY) when the destination is free and the sub position is inside it;
// a blocked cell makes the actor choose a new move with nextMove, and the function returns FALSE.
BOOL em13_getpos(Entity *e) {
    u16 cell;
    u16 newX;
    u16 newY;
    u16 dx;
    u16 dy;
    u32 index;

    cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) |
                 (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    index = (u32)Random() & 0x1f;
    cell = (u16)(em13_randomCellOffsets[index] + cell);
    if (GetCollisionData(cell, 0x4000) != 0) {
        goto nomove;
    }
    if (GetCollisionData(cell, 0x8000) != 0) {
        goto nomove;
    }
    newX = (u16)(((cell & 0x3f) << 4) + 8 + mapState.originX);
    newY = (u16)(((cell & 0xfc0) >> 2) + 8 + mapState.originY);
    if (V(e)->subX == 0 && V(e)->subY == 0) {
        V(e)->warpX = newX;
        V(e)->warpY = newY;
        return TRUE;
    }
    dx = (u16)(newX - V(e)->cellX);
    if (V(e)->subX < dx) {
        goto falseret;
    }
    dy = (u16)(newY - V(e)->cellY);
    if (V(e)->subY < dy) {
        goto falseret;
    }
    V(e)->warpX = newX;
    V(e)->warpY = newY;
    return TRUE;
nomove:
    nextMove(e);
falseret:
    return FALSE;
}

// One step of the warp-out: shakes the position sideways or up and down, by facing, around the warp spot.
void WizWarpVanish(Entity *e) {
    u8 timer = --e->timer;
    if (e->animationState & 1) {
        e->y.HALF.HI = (u16)(V(e)->warpY + wizWarpOffsets[15 - timer]);
    } else {
        e->x.HALF.HI = (u16)(V(e)->warpX + wizWarpOffsets[15 - timer]);
    }
}

// One step of the warp-in: shows the picture and shakes less and less; at timer 0 it stands at the warp spot.
void WizWarpAppear(Entity *e) {
    u8 timer = --e->timer;
    if (timer != 0) {
        e->spriteSettings.draw = 1;
        if (e->animationState & 1) {
            e->y.HALF.HI = (u16)(V(e)->warpY + wizWarpOffsets[timer]);
        } else {
            e->x.HALF.HI = (u16)(V(e)->warpX + wizWarpOffsets[timer]);
        }
    } else {
        e->x.HALF.HI = V(e)->warpX;
        e->y.HALF.HI = V(e)->warpY;
    }
}

// Starts a 16 frame warp-out: switches hits off, remembers the position and plays the warp sound.
void WizVanishInit(Entity *e) {
    e->timer = 0x10;
    e->statusFlags &= 0x7f;
    V(e)->warpX = e->x.HALF.HI;
    V(e)->warpY = e->y.HALF.HI;
    EnqueueSFX(0x5c);
}

// Starts the next warp. A wizzrobe without a fixed area (placed at the map origin) moves to a random player first.
void nextMove(Entity *e) {
    if (V(e)->subX == 0 && V(e)->subY == 0) {
        Entity *target = playerWork[Random() % gameState.playerCount].entity;
        e->x.HALF.HI = target->x.HALF.HI;
        e->y.HALF.HI = target->y.HALF.HI;
    }
    e->action = 1;
}
