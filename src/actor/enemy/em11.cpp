#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"

// Helpers of em10 (lining up and aiming), actor em11, which waits and then jumps at a player, and the entry points of
// em12.

// Goes to sleep when the other axis is in the middle of a cell too, else turns towards that middle and keeps moving.
void nextendmoveset(Entity *e) {
    if ((e->direction & 8) != 0) {
        if ((e->y.HALF.HI & 0xf) == 8) {
            sleepSet(e);
            return;
        }
        if ((u32)(e->y.HALF.HI & 0xf) < 8) {
            e->direction = 0x10;
        } else {
            e->direction = 0;
        }
    } else {
        if ((e->x.HALF.HI & 0xf) == 8) {
            sleepSet(e);
            return;
        }
        if ((u32)(e->x.HALF.HI & 0xf) < 8) {
            e->direction = 8;
        } else {
            e->direction = 0x18;
        }
    }
    e->action = 4;
    InitAnimationForceUpdate(e, (e->direction & 0xff) >> 3);
}

// Starts the falling asleep action.
void sleepSet(Entity *e) {
    e->action = 6;
    InitAnimationForceUpdate(e, 5);
    EnqueueSFX(0x30);
}

// Turns in the one of the four directions nearest to the target; if the way is blocked there, along the other axis.
void dirSet(Entity *e) {
    int desiredDir = GetDirectionToEntity(e, VBP(e)->target);
    u8 currentDir = e->direction;
    if ((e->wallFlags & em11_blockMasks[currentDir >> 3]) != 0) {
        if (((desiredDir + 4) & 0x18) == currentDir) {
            if ((currentDir & 8) != 0) {
                if (VBP(e)->target->y.HALF.HI > e->y.HALF.HI) {
                    desiredDir = 0x10;
                } else if (VBP(e)->target->y.HALF.HI < e->y.HALF.HI) {
                    desiredDir = 0;
                } else {
                    desiredDir = Random() & 0x10;
                }
            } else {
                if (VBP(e)->target->x.HALF.HI > e->x.HALF.HI) {
                    desiredDir = 8;
                } else if (VBP(e)->target->x.HALF.HI < e->x.HALF.HI) {
                    desiredDir = 0x18;
                } else {
                    desiredDir = (u8)((Random() & 0x10) + 8);
                }
            }
        }
    }
    e->direction = (desiredDir + 4) & 0x18;
}

// Per-frame update of em11: runs the handler for the enemy's condition (em11_actions).
void Boss_RunStateTableB(Entity *e) {
    EnemyFunctionHandler(e, em11_actions);
}

// Normal condition: runs the handler of the current action.
void em11_normal(Entity *e) {
    em11_normalActions[e->action](e);
}

// Damage handler of em11: only the shared knockback.
void Boss_GenericKnockbackB(Entity *e) {
    GenericKnockback(e, em11_actions);
}

// Sets up picture and hitbox and starts waiting.
void em11_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em11_hitbox;
    em11_waitSet(e);
}

// Waits for the random time, then looks around.
void em11_wait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->action = 2;
        InitAnimationForceUpdate(e, 1);
    }
}

// Waits for the looking animation to end, then crouches.
void em11_look(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        e->action = 3;
        InitAnimationForceUpdate(e, 2);
    }
}

// When the crouch is over, jumps towards a player (EmGetAimPl).
void em11_tame(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        e->action = 4;
        e->zVelocity = 0x16000;
        e->direction = GetFacingDirection(e, EmGetAimPl());
        InitAnimationForceUpdate(e, 3);
        EnqueueSFX(0x31);
    }
}

// Moves through the air until it lands.
void em11_jump(Entity *e) {
    if ((e->frame & 0x80) == 0) {
        UpdateAnimationSingleFrame(e);
    }
    ProcessMovement0(e);
    if (UpdateGravity(e, 0x1200) != 0) {
        return;
    }
    e->action = 5;
    InitAnimationForceUpdate(e, 4);
}

// Waits for the landing animation to end, then waits again.
void em11_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        em11_waitSet(e);
    }
}

// Starts a wait with a random time from em11_waitTimes.
void em11_waitSet(Entity *e) {
    e->action = 1;
    e->timer = em11_waitTimes[Random() & 3];
    InitAnimationForceUpdate(e, 0);
}

// Per-frame update of em12: runs the handler for the enemy's condition (em12_actions).
void Boss_RunStateTableC(Entity *e) {
    EnemyFunctionHandler(e, em12_actions);
}

// Normal condition of em12: runs the handler of the current action.
void em12_normal(Entity *e) {
    em12_normalActions[e->action](e);
}
