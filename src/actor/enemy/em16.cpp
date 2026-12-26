#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em16.h"

// Actor em16: Em16, em16_normal, em16_damage, em16_init, em16_kyoro, em16_wait, em16_getdir, em16_move, em16_kiran,
// em16_nage, em16_watch, em16_dush, kyoroSet, frontCheck.

// Entry of the actor: runs the state handler for the current action.
void Em16(Entity *e) {
    EnemyFunctionHandler(e, em16_stateTable);
}

// Runs the handler for the current action.
void em16_normal(Entity *e) {
    em16_actionTable[e->action](e);
}

// em16_damage (0x0203cffc): hit reaction of em16; a hit in action 1 or 2 stops the actor, releases its child and turns it
// away from the hit before the generic knockback runs.
void em16_damage(Entity *e) {
    if (e->action - 1 <= 1 && e->contactFlags > 0x83) {
        e->action = 5;
        e->timer = 0x10;
        if (e->child != NULL) {
            e->child->parent = NULL;
        }
        e->direction = ((e->knockbackDirection ^ 0x10) + 4) & 0x18;
        e->animationState = e->direction >> 3;
        InitAnimationForceUpdate(e, em16_animTable[e->animationState]);
    }
    GenericKnockback(e, em16_stateTable);
}

// Init: sets the sprite priority, the ground effect offset and the hitbox, picks a random direction and starts kyoroSet.
void em16_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em16_hitbox;
    e->direction = Random() & 0x18;
    kyoroSet(e);
}

// Action 2: on animation frame 0 of the walk cycle, a nearby child that is ahead of the actor becomes its target.
// Once the frame bit 0x80 is set, the actor goes to action 2 for 0x1e frames.
void em16_kyoro(Entity *e) {
    Entity *child;

    UpdateAnimationSingleFrame(e);
    if (!frontCheck(e)) {
        return;
    }
    child = FindTargetInRange(e, 0x40, 0x40);
    if (child != NULL) {
        switch (e->animationState) {
        case 0:
            if (child->y.HALF.HI < e->y.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 1:
            if (child->x.HALF.HI > e->x.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 2:
            if (child->y.HALF.HI > e->y.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 3:
            if (child->x.HALF.HI < e->x.HALF.HI) {
                V(e)->target = child;
            }
            break;
        }
    }
    if (e->frame & 0x80) {
        e->action = 2;
        e->timer = 0x1e;
        InitAnimationForceUpdate(e, e->animationState);
    }
}

// Action 3: counts the timer down and goes to action 3 when it runs out.
void em16_wait(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 3;
    }
}

// em16_getdir (0x0203d1a4): starts the walk action with a random wait time and picks the walk direction: towards the
// target when there is one (rounded to a quarter turn), random otherwise.
void em16_getdir(Entity *e) {
    e->action = 4;
    e->timer = em16_timerTable[Random() & 3];
    if (V(e)->target == NULL) {
        e->direction = Random() & 0x18;
    } else {
        e->direction = (GetFacingDirection(e, V(e)->target) + 4) & 0x18;
    }
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

// em16_move (0x0203d218): walking state; picks a new random direction when the front is blocked, otherwise counts the
// timer down and goes looking (kyoroSet) when it ends.
void em16_move(Entity *e) {
    u8 newDir;
    int animIndex;

    UpdateAnimationSingleFrame(e);
    if (!frontCheck(e)) {
        return;
    }
    if (ProcessMovement0(e) == 0) {
        newDir = Random() & 0x18;
        if (e->direction == newDir) {
            return;
        }
        animIndex = newDir >> 3;
        e->direction = newDir;
        e->animationState = animIndex;
        InitAnimationForceUpdate(e, e->animationState + 8);
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        kyoroSet(e);
    }
}

// Action 6: when the timer runs out, it attacks the target with speed 0x200 and knockback 0x14 (action 8),
// or drops its child and goes to action 6 when there is no target.
void em16_kiran(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (V(e)->target != NULL) {
        e->action = 8;
        e->speed = 0x200;
        e->attackKnockback = 0x14;
        InitAnimationForceUpdate(e, e->animationState + 8);
    } else {
        e->action = 6;
        e->child = NULL;
        InitAnimationForceUpdate(e, e->animationState + 0xc);
    }
}

// Action 7 (throw): with frame bit 0x80 set, returns to kyoroSet or starts the child's action 7. Otherwise, when the
// frame counter is set, it fires a new projectile (EmGetTama kind 7) and gives it the actor's direction.
void em16_nage(Entity *e) {
    Entity *tama;

    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        if (e->child != NULL) {
            e->action = 7;
            InitAnimationForceUpdate(e, e->animationState);
        } else {
            kyoroSet(e);
        }
        return;
    }
    if (e->frame == 0) {
        return;
    }
    tama = EmGetTama(e, 7, 0);
    if (tama == NULL) {
        return;
    }
    tama->direction = e->direction;
    tama->parent = e;
    e->frame = 0;
    e->child = tama;
    V(e)->target = NULL;
    V(e)->waitTimer = 0x3c;
}

// Action 8 (watch): with a child, and a target, the actor starts the attack (speed 0x200, knockback 0x14).
void em16_watch(Entity *e) {
    if (e->child != NULL) {
        if (V(e)->target == NULL) {
            return;
        }
        e->action = 8;
        e->speed = 0x200;
        e->attackKnockback = 0x14;
        InitAnimationForceUpdate(e, e->animationState + 8);
    } else {
        kyoroSet(e);
    }
}

// Dash: once the actor is not blocked (ProcessMovement0 is zero), it turns around and moves with speed 0x80.
void em16_dush(Entity *e) {
    func_02085990(e);
    if (ProcessMovement0(e) != 0) {
        return;
    }
    e->speed = 0x80;
    e->attackKnockback = 0xc;
    e->direction = e->direction ^ 0x10;
    kyoroSet(e);
}

// Starts the walk: action 1, no target, the animation for the current direction (index + 4).
void kyoroSet(Entity *e) {
    e->action = 1;
    V(e)->target = NULL;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
}

// Returns 1 while the wait timer runs or the direction does not match CheckPlayerInLine(e, 0xc). Otherwise it spawns a
// 0x38-byte child (the target, when there is one), starts action 5 and returns 0.
BOOL frontCheck(Entity *e) {
    Entity *child;

    if (V(e)->waitTimer == 0) {
        if ((u32)(e->direction | 0x80) == CheckPlayerInLine(e, 0xc)) {
            child = FindTargetInRange(e, 0x38, 0x38);
            if (child != NULL) {
                V(e)->target = child;
                e->timer = 0x1e;
            } else {
                V(e)->target = NULL;
                e->timer = 0x10;
            }
            e->action = 5;
            InitAnimationForceUpdate(e, em16_animTable[e->animationState]);
            return 0;
        }
    } else {
        V(e)->waitTimer--;
    }
    return 1;
}
