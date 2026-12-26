#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em21.h"
#include "actor/enemy/em21_buttobi.h"
#include "actor/enemy/em21_2.h"
#include "engine/player.h"

// Actor em21: Em21, em21_normal, em21_knockback, em21_buttobi, em21_die, em21_init, em21_revivalwait, em21_move,
// em21_jumpInit, em21_jump, em21_jumpEnd, em21_crossCheck, Em22.

void Em21(Entity *e) {
    em21_stateTable[GetNextFunction(e)](e);
}

void em21_normal(Entity *e) {
    em21_actionTable[e->action](e);
}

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
    func_02084828(e);
    e->speed = savedSpeed;
    e->direction = savedDirection;
}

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
    func_02084828(e);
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

void em21_jump(Entity *e) {
    UpdateAnimationSingleFrame(e);
    func_02084828(e);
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

void Em22(Entity *e) {
    EnemyFunctionHandler(e, em22_stateTable);
}
