#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em21_buttobi.h"
#include "actor/enemy/em21_2.h"
#include "engine/player.h"

// Actor em21: swims hidden in the water and leaps at a swimming player. When killed, a new one comes back later (not
// for type 1).

void em21_normal(Entity *e);
void em21_knockback(Entity *e);
void em21_die(Entity *e);
void em21_init(Entity *e);
void em21_revivalwait(Entity *e);
void em21_move(Entity *e);
void em21_jumpInit(Entity *e);
void em21_jump(Entity *e);
void em21_jumpEnd(Entity *e);

// Index = result of GetNextFunction
static const EntityFunc em21_stateTable[] = {
    em21_normal, em21_knockback, em21_buttobi, em21_die, GenericConfused, EnemyVanish,
};
// Index = e->action
static const EntityFunc em21_actionTable[] = {
    em21_init, em21_revivalwait, em21_move, em21_jumpInit, em21_jump, em21_jumpEnd,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em21_anim0[] = {0, 8, 0, 0, 1, 8, 0, 0, 2, 8, 0, 0x80, 0xc, 0};
static const u8 em21_anim1[] = {3, 8, 0, 0, 4, 8, 0, 0, 5, 8, 0, 0x80, 0xc, 0};
static const u8 em21_anim2[] = {6, 8, 0, 0, 7, 8, 0, 0, 8, 8, 0, 0x80, 0xc, 0};
static const u8 em21_anim3[] = {9, 8, 0, 0, 10, 8, 0, 0, 11, 8, 0, 0x80, 0xc, 0};
static const u8 em21_anim4[] = {12, 8, 0, 0, 13, 8, 0, 0, 14, 8, 0, 0x80, 0xc, 0};
static const u8 em21_anim5[] = {9, 8, 1, 0, 10, 8, 1, 0, 11, 8, 1, 0x80, 0xc, 0};
static const u8 em21_anim6[] = {6, 8, 1, 0, 7, 8, 1, 0, 8, 8, 1, 0x80, 0xc, 0};
static const u8 em21_anim7[] = {3, 8, 1, 0, 4, 8, 1, 0, 5, 8, 1, 0x80, 0xc, 0};
static const u8 em21_anim8[] = {21, 10, 0, 0, 22, 10, 0, 0, 23, 255, 0, 0x80, 4, 0};
static const u8 em21_anim9[] = {15, 10, 1, 0, 16, 10, 1, 0, 17, 255, 1, 0x80, 4, 0};
static const u8 em21_anim10[] = {18, 10, 0, 0, 19, 10, 0, 0, 20, 255, 0, 0x80, 4, 0};
static const u8 em21_anim11[] = {15, 10, 0, 0, 16, 10, 0, 0, 17, 255, 0, 0x80, 4, 0};
static const u8 em21_anim12[] = {24, 8, 0, 0, 25, 8, 0, 0, 26, 8, 0, 0x80, 0xc, 0};
extern const u8 *const em21_anims[] = {
    em21_anim0, em21_anim1, em21_anim2, em21_anim3, em21_anim4, em21_anim5, em21_anim6, em21_anim7, em21_anim8,
    em21_anim9, em21_anim10, em21_anim11, em21_anim12,
};

static const u8 em21_hitbox[] = {0, 0, 8, 4, 4, 8, 6, 6};

// Per-frame update: runs the handler for the enemy's condition.
void Em21(Entity *e) {
    em21_stateTable[GetNextFunction(e)](e);
}

// Normal condition: runs the handler of the current action.
void em21_normal(Entity *e) {
    em21_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em21_knockback(Entity *e) {
    GenericKnockback(e, em21_stateTable);
}

// Runs the knock-back move with the base direction and a fixed speed, then restores both.
void em21_buttobi(Entity *e) {
    u16 savedSpeed;
    u8 savedDirection;

    if ((s8)e->knockbackDuration > 0) {
        e->knockbackDuration--;
    } else {
        e->knockbackDuration++;
    }
    savedDirection = e->direction;
    savedSpeed = e->speed;
    e->speed = 0x280;
    e->direction = e->knockbackDirection;
    ProcessMovement4(e);
    e->speed = savedSpeed;
    e->direction = savedDirection;
}

// Creates the replacement at the start position, to come back after 570 frames, and dies.
void em21_die(Entity *e) {
    Entity *child = GetEnemyWork(0x21);
    if (child != NULL) {
        ObjPosCopy(e, child);
        child->x.HALF.HI = VARS(Vars_em21, e)->posX;
        child->y.HALF.HI = VARS(Vars_em21, e)->posY;
        child->z.HALF.HI = 0;
        VARS(Vars_em21, child)->revivalTimer = 0x23a;
        child->type = e->type;
    }
    EmDie(e);
}

// Remembers the start position and starts swimming, or waiting to come back. Type 1 has its own palette and leaps more
// often.
void em21_init(Entity *e) {
    int dir;
    e->groundFxOffsetY = 5;
    e->hitbox = em21_hitbox;
    e->timer = 0xf0;
    dir = Random() & 0x1c;
    e->direction = dir;
    e->animationState = dir >> 2;
    VARS(Vars_em21, e)->posX = e->x.HALF.HI;
    VARS(Vars_em21, e)->posY = e->y.HALF.HI;
    VARS(Vars_em21, e)->waitTimer = (Random() & 0x70) + 0xf0;
    if (VARS(Vars_em21, e)->revivalTimer != 0) {
        e->action = 1;
        e->statusFlags &= 0x7f;
        InitAnimationForceUpdate(e, 0xc);
    } else {
        e->action = 2;
        e->spriteSettings.draw = 1;
        InitAnimationForceUpdate(e, e->animationState);
    }
    if (e->type == 1) {
        e->spriteSettings.basePalette = 0xd;
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        VARS(Vars_em21, e)->waitTimer = (Random() & 0x40) + 0x78;
    }
}

// Waits to come back and shows itself for the last 90 frames. Type 1 never comes back.
void em21_revivalwait(Entity *e) {
    if (e->type == 1) {
        return;
    }
    if (--VARS(Vars_em21, e)->revivalTimer == 0) {
        e->action = 2;
        e->statusFlags |= 0x80;
        InitAnimationForceUpdate(e, e->animationState);
        return;
    }
    if (VARS(Vars_em21, e)->revivalTimer == 0x5a) {
        e->spriteSettings.draw = 1;
    }
    UpdateAnimationSingleFrame(e);
}

// Swims, changing direction every 240 frames or at walls, until em21_crossCheck says to leap.
void em21_move(Entity *e) {
    int dir;
    u8 result;
    result = em21_crossCheck(e);
    if ((result & 0x80) != 0) {
        e->action = 3;
        e->timer = 0x10;
        e->direction = result & 0x18;
        e->statusFlags &= 0x7f;
        InitAnimationForceUpdate(e, 0xc);
        return;
    }
    UpdateAnimationSingleFrame(e);
    ProcessMovement4(e);
    if (--e->timer != 0) {
        if (e->wallFlags == 0) {
            return;
        }
    }
    e->timer = 0xf0;
    e->statusFlags |= 0x80;
    dir = Random() & 0x1c;
    e->direction = dir;
    e->animationState = dir >> 2;
    InitAnimationForceUpdate(e, e->animationState);
}

// Waits 16 frames, then leaps out of the water with a splash.
void em21_jumpInit(Entity *e) {
    u8 anim;
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 4;
    e->speed = 0x180;
    e->zVelocity = 0x1c000;
    e->statusFlags |= 0x80;
    e->hitType = 0x33;
    anim = (e->direction >> 3) + 8;
    InitAnimationForceUpdate(e, anim);
    MizupochaSet(e);
}

// Flies until it is back in the water, with another splash.
void em21_jump(Entity *e) {
    UpdateAnimationSingleFrame(e);
    ProcessMovement4(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action = 5;
    e->timer = 0x10;
    e->speed = 0x80;
    e->statusFlags &= 0x7f;
    e->hitType = 0x32;
    InitAnimationForceUpdate(e, 0xc);
    MizupochaSet(e);
}

// Short pause after the leap, then swims again.
void em21_jumpEnd(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 2;
    e->timer = 1;
    VARS(Vars_em21, e)->waitTimer = (Random() & 0x70) + 0xf0;
    if (e->type != 1) {
        return;
    }
    VARS(Vars_em21, e)->waitTimer = (Random() & 0x40) + 0x78;
}

// Returns the direction (0x80 | direction) in which the target is crossing within reach of e, or the wait-timer result.
u8 em21_crossCheck(Entity *e) {
    s32 idx;
    Entity *target;
    s32 dx;
    s32 ex, tx;
    s32 dy;
    u8 result;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        idx = frameCounter.frame & 3;
    } else {
        idx = *Knife_Single_SinglePlay_GetInstance();
    }
    target = playerWork[idx].entity;
    if (target != NULL) {
        if (playerWork[target->type].swimState == 0) {
            return 0;
        }
        ex = e->x.HALF.HI;
        tx = target->x.HALF.HI;
        dx = tx - ex;
        if ((u16)(dx + 0x12) <= 0x24) {
            dy = target->y.HALF.HI - e->y.HALF.HI;
            if ((u16)(dy + 0x40) <= 0x80) {
                result = 0x80;
                if (e->y.HALF.HI <= target->y.HALF.HI) {
                    result = 0x90;
                }
                return result;
            }
        }
        if ((u16)(dx + 0x40) <= 0x80) {
            dy = target->y.HALF.HI - e->y.HALF.HI;
            if ((u16)(dy + 0x12) <= 0x24) {
                result = 0x98;
                if (ex <= tx) {
                    result = 0x88;
                }
                return result;
            }
        }
    }
    VARS(Vars_em21, e)->waitTimer--;
    if (VARS(Vars_em21, e)->waitTimer != 0) {
        return 0;
    }
    return (e->direction & 0x18) | 0x80;
}
