#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1c.h"
#include "engine/player.h"
#include "types.h"

// Actor em1c: Em1c, em1c_normal, em1c_damage, em1c_init, em1c_wait, em1c_move, em1c_attackInit, em1c_attack,
// em1c_attackEnd, charMove, em1c_waitSet.

void Em1c(Entity *e) {
    EnemyFunctionHandler(e, em1c_actions);
}

void em1c_normal(Entity *e) {
    if (e->action != 0) {
        EmMagneMove(e, 0x80);
    }
    em1c_normalActions[e->action](e);
}

void em1c_damage(Entity *e) {
    GenericKnockback(e, em1c_actions);
}

void em1c_init(Entity *e) {
    Vars_Em1c *vars = VARS(Vars_Em1c, e);
    Entity *tama;

    tama = EmGetTama(e, 6, 0);
    if (tama == NULL) {
        return;
    }
    tama->parent = e;
    e->child = tama;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->statusFlags |= 0x80;
    e->hitbox = em1c_hitbox;
    em1c_waitSet(e);
    e->animationState = 0xff;
    e->direction = Random() & 0x18;
    vars->grabbed = NULL;
    em1c_sharedState.timer = 0;
    em1c_sharedState.lastControlledPlayer = 0;
}

extern const u8 em1c_searchRanges[];   // lengths indexed by timer >> 4
extern const u8 em1c_moveTimes[];   // timers indexed by Random() & 3

// Wait: counts the shared timer and the own timer down. When the timer ends the actor picks a new timer and direction;
// while it waits it looks for an object to hold (and keeps the shared state updated when the Knife state changes).
void em1c_wait(Entity *e) {
    void *app;

    charMove(e, 0);
    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) == 0) {
        if (em1c_sharedState.lastControlledPlayer != *Knife_Single_SinglePlay_GetInstance()) {
            em1c_sharedState.lastControlledPlayer = *Knife_Single_SinglePlay_GetInstance();
            em1c_sharedState.timer = 0x5a;
        }
    }
    if (em1c_sharedState.timer != 0) {
        em1c_sharedState.timer -= 1;
    }
    e->timer -= 1;
    if (e->timer == 0) {
        e->action = 2;
        e->timer = em1c_moveTimes[Random() & 3];
        if (VARS(Vars_Em1c, e)->grabbed != NULL) {
            e->direction = (GetDirectionToEntity(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
            return;
        }
        e->direction = Random() & 0x18;
        return;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        u8 size = em1c_searchRanges[e->timer >> 4];
        VARS(Vars_Em1c, e)->grabbed = FindTargetInRange(e, size, size);
        if (VARS(Vars_Em1c, e)->grabbed == NULL || em1c_sharedState.timer == 0) {
            VARS(Vars_Em1c, e)->grabbed = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        if (VARS(Vars_Em1c, e)->grabbed != NULL) {
            e->direction = (GetFacingDirection(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
        }
    }
    if (VARS(Vars_Em1c, e)->grabbed != NULL) {
        return;
    }
    {
        u8 size = em1c_searchRanges[e->timer >> 4];
        Entity *found = FindTargetInRange(e, size, size);
        VARS(Vars_Em1c, e)->grabbed = found;
        if (found == NULL) {
            return;
        }
        e->direction = (GetFacingDirection(e, found) + 4) & 0x18;
    }
}

// Move: the actor walks with charMove, and stops at the end of its timer or when a grab is possible (the input bit 0x80).
void em1c_move(Entity *e) {
    void *app;
    u32 input;

    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) == 0) {
        if (em1c_sharedState.lastControlledPlayer != *Knife_Single_SinglePlay_GetInstance()) {
            em1c_sharedState.lastControlledPlayer = *Knife_Single_SinglePlay_GetInstance();
            em1c_sharedState.timer = 0x5a;
        }
    }
    if (em1c_sharedState.timer != 0) {
        em1c_sharedState.timer -= 1;
    }
    charMove(e, 0x10);
    if (VARS(Vars_Em1c, e)->cooldown != 0) {
        VARS(Vars_Em1c, e)->cooldown -= 1;
    }
    if (ProcessMovement0(e) == 0) {
        e->timer = 1;
    }
    e->timer -= 1;
    if (VARS(Vars_Em1c, e)->cooldown == 0) {
        input = CheckPlayerInLine(e, 0x10);
        if ((input & 0x80) != 0) {
            if (KnifeApp_isWirelessMode(app) == 0) {
                if (em1c_sharedState.timer != 0) {
                    return;
                }
                e->action = 3;
                e->timer = 0x10;
                e->subtimer = 1;
                e->direction = (GetFacingDirection(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
                return;
            }
            e->action = 3;
            e->timer = 0x10;
            e->subtimer = 1;
            e->direction = input & 0x18;
            return;
        }
    }
    if (e->timer == 0) {
        em1c_waitSet(e);
    }
}

// Attack entry: moves with charMove; once bit 1 of the flags is set it switches to action 4 and the attack animation.
void em1c_attackInit(Entity *e) {
    charMove(e, 0);
    if ((e->subtimer & 0x2) == 0) {
        return;
    }
    e->action = 4;
    InitAnimationForceUpdate(e, (u8)(e->animationState + 0x20));
}

// em1c attack state: runs the attack animation while bit 1 of the flags is set and restarts it when the frame flag 0x20
// shows up; when bit 7 is set the attack ends (action 5, direction recalculated by charMove).
void em1c_attack(Entity *e) {
    if (e->subtimer & 0x2) {
        UpdateAnimationSingleFrame(e);
        if (e->frame & 0x20) {
            e->subtimer &= 0xfd;
            e->frame &= 0xf;
        }
    }
    if (e->subtimer & 0x80) {
        e->action = 5;
        e->animationState = 0xff;
        charMove(e, 0);
    }
}

// Attack end: moves with charMove; when the flags are clear it goes back to waiting.
void em1c_attackEnd(Entity *e) {
    charMove(e, 0);
    if (e->subtimer == 0) {
        em1c_waitSet(e);
        VARS(Vars_Em1c, e)->cooldown = 0x78;
    }
}

// charMove (0x0202fa80): when the quadrant the child faces (looked up from the child's direction) or the facing direction
// of the enemy changed, caches both and restarts the animation for the new pair.
void charMove(Entity *e, u8 mode) {
    int quadrant = em1c_charAnimTable[((e->child->direction + 4) & 0x18) >> 3];
    if (quadrant == VARS(Vars_Em1c, e)->cachedQuadrant && (e->direction >> 3) == e->animationState) {
        return;
    }
    VARS(Vars_Em1c, e)->cachedQuadrant = quadrant;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, mode + (e->animationState << 2) + VARS(Vars_Em1c, e)->cachedQuadrant);
}

// Wait state setter.
void em1c_waitSet(Entity *e) {
    e->action = 1;
    e->timer = 0x3c;
    e->subtimer = 0;
}
