#include "engine/functions.h"
#include "actor/enemy/em15.h"
#include "global.h"

// Actor em15, a wizzrobe that appears near the chosen player, shoots and warps away.

void em15_init(Entity *e);
void em15_targetInit(Entity *e);
void em15_getpos_03cd90(Entity *e);
void em15_appear(Entity *e);
void em15_move(Entity *e);
void em15_attack(Entity *e);
void em15_vanish(Entity *e);
void em15_wait(Entity *e);
void em15_normal(Entity *e);
void em15_damage(Entity *e);
void em15_stop(Entity *e);

static const u8 em15_hitbox[] = {0, 2, 0, 0, 0, 0, 5, 6};
static const EntityFunc em15_actionTable[] = {
    em15_init, em15_targetInit, em15_getpos_03cd90, em15_appear, em15_move, em15_attack, em15_vanish, em15_wait,
};
static const EntityFunc em15_stateTable[] = {em15_normal, em15_damage, KnockbackMove, EmDie, em15_stop, EnemyVanish};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em15_anim0[] = {12, 48, 0, 0, 13, 6, 0, 0, 14, 6, 0, 0x80, 0xc, 0};
static const u8 em15_anim1[] = {6, 48, 1, 0, 7, 6, 1, 0, 8, 6, 1, 0x80, 0xc, 0};
static const u8 em15_anim2[] = {0, 48, 0, 0, 1, 6, 0, 0, 2, 6, 0, 0x80, 0xc, 0};
static const u8 em15_anim3[] = {6, 48, 0, 0, 7, 6, 0, 0, 8, 6, 0, 0x80, 0xc, 0};
static const u8 em15_anim4[] = {
    15, 48, 0, 0, 16, 6, 0, 0, 17, 6, 0, 0, 12, 32, 0, 1, 13, 6, 0, 0, 14, 6, 0, 0x80,
    0xc, 0,
};
static const u8 em15_anim5[] = {9, 48, 1, 0, 10, 6, 1, 0, 11, 6, 1, 0, 6, 32, 1, 1, 7, 6, 1, 0, 8, 6, 1, 0x80, 0xc, 0};
static const u8 em15_anim6[] = {3, 48, 0, 0, 4, 6, 0, 0, 5, 6, 0, 0, 0, 32, 0, 1, 1, 6, 0, 0, 2, 6, 0, 0x80, 0xc, 0};
static const u8 em15_anim7[] = {9, 48, 0, 0, 10, 6, 0, 0, 11, 6, 0, 0, 6, 32, 0, 1, 7, 6, 0, 0, 8, 6, 0, 0x80, 0xc, 0};
extern const u8 *const em15_anims[] = {
    em15_anim0, em15_anim1, em15_anim2, em15_anim3, em15_anim4, em15_anim5, em15_anim6, em15_anim7,
};

static const s16 em15_targetOffsets[] = {
    -64, 48, -48, 64, -48, 64, -64, 48, -64, -48, -48, -64, -48, -64, -64, -48, 64, -48, 48, -64, 48, -64, 64, -48,
    64, 48, 48, 64, 48, 64, 64, 48,
};

// Per-frame update: clears unk_6b when entryFlag is 1, then runs the handler for the enemy's condition.
void Em15(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em15_stateTable);
}

// Normal condition: runs the handler of the current action.
void em15_normal(Entity *e) {
    em15_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em15_damage(Entity *e) {
    GenericKnockback(e, em15_stateTable);
}

// Stun handler: runs the shared stun code and puts the height back to 2 when the stun is over.
void em15_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

// Sets the hidden time to 30 frames for each step of timer plus one, and the hitbox.
void em15_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (u16)((e->timer + 1) * 30);
    e->groundFxOffsetY = 5;
    e->hitbox = em15_hitbox;
}

// Chooses the player to attack (WizGetTarget).
void em15_targetInit(Entity *e) {
    e->action = 2;
    WizGetTarget(e);
}

// Waits until a free spot near the target is found, then starts to appear.
void em15_getpos_03cd90(Entity *e) {
    if (!em15_getpos_03cf18(e)) {
        return;
    }
    e->action = 3;
    e->timer = 0x10;
    SoundReqClipped(e, 0x5c);
}

// Warp-in effect, then it can be hit and gets ready to shoot.
void em15_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpAppear(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    e->statusFlags |= 0x80;
}

// After 16 frames shoots (tama 5, type 3, aimed 3 direction steps to the side), retrying while no object is free.
void em15_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    Entity *tama = GetTamaWork(5);
    if (tama == NULL) {
        e->timer++;
        return;
    }
    tama->type = 3;
    tama->direction = (e->direction - 3) & 0x1f;
    tama->parent = e;
    e->action = 5;
    e->timer = 0x69;
    InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
}

// Waits 105 frames after the shot, then starts to warp away.
void em15_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

// Warp-out effect, then stays hidden for waitFrames.
void em15_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpVanish(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 7;
    V(e)->waitTimer = V(e)->waitFrames;
    e->spriteSettings.draw = 0;
}

// Waits while hidden, then starts over.
void em15_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer == 0) {
        e->action = 1;
    }
}

// Actor fields of em15 past the shared Entity fields.
typedef struct Vars_Em15GetPos {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s16 spawnX; // x of the position when it was placed
    /* 72 */ s16 spawnY; // y of the position when it was placed
} Vars_Em15GetPos;

// Places the actor at a random offset (em15_targetOffsets) from its target (child) and turns it towards the target.
// Returns FALSE when that spot is blocked (collision value 1 to 0x1f).
BOOL em15_getpos_03cf18(Entity *e) {
    Entity *parent;
    u32 blockFlag;
    s32 turn;
    s32 facing;
    const s16 *offset;

    offset = &em15_targetOffsets[Random() & 0x1e];
    parent = e->child;
    e->x.HALF.HI = parent->x.HALF.HI + offset[0];
    e->y.HALF.HI = parent->y.HALF.HI + offset[1];
    e->layer = parent->layer;
    ResolveCollisionLayer(e);
    blockFlag = GetCollisionDataAtEntity(e);
    if (blockFlag != 0 && blockFlag < 0x20) {
        return FALSE;
    }
    VARS(Vars_Em15GetPos, e)->spawnX = e->x.HALF.HI;
    VARS(Vars_Em15GetPos, e)->spawnY = e->y.HALF.HI;
    turn = GetDirectionToEntity(e, e->child) + 4;
    facing = turn & 0x18;
    e->direction = facing;
    e->animationState = facing >> 3;
    InitAnimationForceUpdate(e, e->animationState);
    return TRUE;
}
