#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em19_6.h"
#include "actor/enemy/em19.h"
#include "actor/enemy/em19_4.h"
#include "actor/enemy/em19_move.h"
#include "actor/enemy/waitset.h"

// Actor em19: type 2 is an enemy that hides under an object, the other types are that object (bgobj). It peeks out,
// walks under the object when a player is in line, and panics when the object is broken or it is hurt.

// Per-frame update: the enemy (type 2) runs the handler for its condition and keeps the object on top of it; the object
// runs its own action.
void Em19(Entity *e) {
    if (e->type == 2) {
        EnemyFunctionHandler(e, em19_stateTable);
        if (e->parent != 0) {
            bgobj_poscopy(e);
        }
        return;
    }
    em19_mainTable[e->action](e);
}

// Normal condition: runs the handler of the current action.
void em19_normal(Entity *e) {
    em19_actionTable[e->action](e);
}

// Damage handler: being pushed makes it walk; losing health or being stunned breaks the object and starts the panic
// (action 7). Then the shared knockback.
void em19_damage(Entity *e) {
    if (e->knockbackDuration != 0 && e->action != 3 && e->action < 7) {
        e->action = 3;
        e->timer = 0;
        e->spriteSettings.draw = 1;
        e->animationState = 2;
        InitAnimationForceUpdate(e, 2);
    }
    if (VARS(Vars_em19, e)->lastHealth != e->health || e->confusedTime != 0) {
        if (e->parent != NULL) {
            effectset(e->parent);
            e->parent->health = 0;
            e->parent = NULL;
            if (e->confusedTime != 0) {
                e->spriteSettings.draw = 1;
                e->animationState = 2;
                InitAnimationForceUpdate(e, 2);
            }
        }
        if (e->action < 7) {
            e->action = 7;
        }
        VARS(Vars_em19, e)->lastHealth = e->health;
    }
    if (e->zVelocity == 0x18000 && e->contactFlags == 0x80) {
        e->zVelocity = 0;
    }
    GenericKnockback(e, em19_stateTable);
}

// Takes hitType from em19_poseTable by the object's type and sets a random time before the first peek.
void em19_init(Entity *e) {
    u8 type;
    u8 health;
    u16 pose;
    e->action = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em19_hitbox;
    type = e->parent->type;
    health = e->health;
    pose = em19_poseTable[type];
    VARS(Vars_em19, e)->lastHealth = health;
    e->hitType = pose;
    VARS(Vars_em19, e)->moveTimer = (Random() & 0x1f) + 0x1e;
}

// functions.h declares CheckPlayerInLine/CheckTargetInLine as returning u32; the ROM passes the result on without an and-mask,
// so the original return type is u8 (proposed shared change). Until functions.h is changed these calls go through
// a function pointer type with the u8 return.
typedef u8 (*Em19DirQuery)(Entity *e, int a);
typedef u8 (*Em19DirQueryTarget)(Entity *e, int a, Entity *target);

// Hidden. A player in range and in line makes it walk at them; with no player near it now and then peeks out (1 in 32,
// every 60 frames).
void em19_wait(Entity *e) {
    if (VARS(Vars_em19, e)->waitTimer != 0) {
        VARS(Vars_em19, e)->waitTimer--;
        return;
    }
    if (FindTargetInRange(e, 0x68, 0x48) == NULL) {
        if (VARS(Vars_em19, e)->moveTimer != 0) {
            VARS(Vars_em19, e)->moveTimer--;
            return;
        }
        VARS(Vars_em19, e)->moveTimer = 0x3c;
        if ((Random() & 0x1f) != 0) {
            return;
        }
        e->action = 2;
        e->spriteSettings.draw = 1;
        e->animationState = 0;
        InitAnimationForceUpdate(e, 0);
    } else {
        u8 r = ((Em19DirQuery)CheckPlayerInLine)(e, 0xe);
        if ((r & 0x80) != 0) {
            e->spriteSettings.draw = 1;
            bgobj_moveset(e, r);
        }
    }
}

// Looks around (kyorokyoro): a target (child) in line makes it walk, else it hides again when the animation ends.
void em19_kyorokyoro(Entity *e) {
    u8 r;
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        r = ((Em19DirQueryTarget)CheckTargetInLine)(e, 0xe, e->child);
        if ((r & 0x80) != 0) {
            bgobj_moveset(e, r);
        }
    } else {
        waitset(e);
    }
}

// Walks along the grid: when the entity is centred on a cell in one axis it waits for the other axis, turns around when
// blocked and starts the next action when centred on both. The returns inside the arms keep the stores separate.
void em19_move(Entity *e) {
    int pos;
    u8 dir;

    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    dir = e->direction;
    if ((dir & 8) != 0) {
        if ((e->x.HALF.HI & 0xf) == 8) {
            pos = e->y.HALF.HI & 0xf;
            if (pos == 8) {
                setActionAnim3(e);
                return;
            }
            e->action = 4;
            if (pos < 8) {
                e->direction = 0x10;
                return;
            }
            e->direction = 0;
            return;
        }
        if ((e->wallFlags & 0xee00) != 0) {
            e->direction = dir ^ 0x10;
        }
        return;
    }
    if ((e->y.HALF.HI & 0xf) == 8) {
        pos = e->x.HALF.HI & 0xf;
        if (pos == 8) {
            setActionAnim3(e);
            return;
        }
        e->action = 4;
        if (pos < 8) {
            e->direction = 8;
            return;
        }
        e->direction = 0x18;
        return;
    }
    if ((e->wallFlags & 0xee) != 0) {
        e->direction = dir ^ 0x10;
    }
}

// Walks until it is in the middle of a cell on its axis, then stops to look around.
void em19_move2(Entity *e) {
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if ((e->direction & 8) != 0) {
        if ((e->x.HALF.HI & 0xf) == 8) {
            setActionAnim3(e);
        }
        return;
    }
    if ((e->y.HALF.HI & 0xf) == 8) {
        setActionAnim3(e);
    }
}

// functions.h declares CheckPlayerInLine/CheckTargetInLine as returning u32; the ROM passes the result on without an and-mask,
// so the original return type is u8 (proposed shared change). Until functions.h is changed these calls go through
// a function pointer type with the u8 return.

// Looks around after walking: a player in line makes it walk again, else it sits down when the animation ends.
void em19_kyorokyoro2(Entity *e) {
    u8 r;
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        e->action = 6;
        e->animationState = 4;
        InitAnimationForceUpdate(e, 4);
        return;
    }
    r = ((Em19DirQuery)CheckPlayerInLine)(e, 0xe);
    if ((r & 0x80) == 0) {
        return;
    }
    bgobj_moveset(e, r);
}

// Waits for the sitting animation to end, then hides.
void em19_sitdown(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        waitset(e);
    }
}

// Starts the panic (atafuta, flurry).
void em19_atafutainit(Entity *e) {
    e->action = 8;
    e->timer = 0xf;
    e->spriteSettings.draw = 1;
    e->hitType = 6;
    e->animationState = 2;
    InitAnimationForceUpdate(e, 2);
}

// Waits 15 frames and until it has landed.
void em19_atafutawait(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (UpdateGravity(e, 0x2000) == 0) {
        e->action = 9;
        e->timer = 1;
    }
}

// Panic: runs diagonally, bouncing off walls, with a new random direction every 256 frames.
void em19_atafuta(Entity *e) {
    if (--e->timer == 0) {
        e->direction = (Random() & 0x18) + 4;
    }
    ProcessMovement0Reflect(e);
    func_02085990(e);
}
