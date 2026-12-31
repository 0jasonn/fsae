#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em19_6.h"
#include "actor/enemy/em19.h"
#include "actor/enemy/em19_4.h"
#include "actor/enemy/em19_move.h"
#include "actor/enemy/waitset.h"
#include "actor/enemy/bgobj_6.h"
#include "types.h"
#include "actor/enemy/effectset.h"

// Actor em19: type 2 is an enemy that hides under an object, the other types are that object (bgobj). It peeks out,
// walks under the object when a player is in line, and panics when the object is broken or it is hurt. The object can be
// lifted and breaks into an effect once it has been thrown.

void em19_init(Entity *e);
void em19_wait(Entity *e);
void em19_kyorokyoro(Entity *e);
void em19_move2(Entity *e);
void em19_kyorokyoro2(Entity *e);
void em19_sitdown(Entity *e);
void em19_atafutainit(Entity *e);
void em19_atafutawait(Entity *e);
void em19_atafuta(Entity *e);
void bgobj_lift(Entity *e);
void em19_normal(Entity *e);
void em19_damage(Entity *e);
void bgobj_lift_init(Entity *e);
void bgobj_lift_nop1(Entity *e);
void bgobj_lift_throw(Entity *e);
void bgobj_lift_nop3(Entity *e);

// Index = e->action
static const EntityFunc em19_actionTable[] = {
    em19_init, em19_wait, em19_kyorokyoro, em19_move, em19_move2, em19_kyorokyoro2, em19_sitdown, em19_atafutainit,
    em19_atafutawait, em19_atafuta,
};
// Dispatch by e->action for the child Em19 type
static const EntityFunc em19_mainTable[] = {bgobj_init, bgobj_move, bgobj_lift};
static const u8 bgobj_moveTimerTable[] = {64, 80, 96, 80};
static const u16 em19_hitTypeTable[] = {6, 39}; // hitType per parent type
static const u8 effectset_effectTypes[] = {3, 4};
static const u8 em19_hitbox[] = {0, 0, 7, 4, 4, 7, 6, 6};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em19_anim0[] = {
    0, 15, 0, 0, 1, 15, 0, 1, 2, 15, 0, 1, 1, 6, 0, 1, 3, 15, 0, 1, 1, 15, 0, 1,
    0, 15, 0, 0, 0, 255, 0, 0x80,
};
static const u8 em19_anim1[] = {4, 7, 0, 0, 5, 31, 0, 1, 5, 255, 0, 0x80};
static const u8 em19_anim2[] = {6, 12, 0, 0, 7, 12, 0, 1, 8, 12, 0, 0, 9, 12, 0, 0x80, 0x10, 0};
static const u8 em19_anim3[] = {10, 15, 0, 0, 11, 15, 0, 0, 10, 6, 0, 0, 12, 15, 0, 0, 10, 15, 0, 0, 10, 255, 0, 0x80};
static const u8 em19_anim4[] = {5, 7, 0, 0, 4, 7, 0, 1, 4, 255, 0, 0x81};
extern const u8 *const em19_anims[] = {em19_anim0, em19_anim1, em19_anim2, em19_anim3, em19_anim4};

// GenericKnockback table of em19
static const EntityFunc em19_stateTable[] = {
    em19_normal, em19_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const s8 bgobj_poscopyTable[] = {-1, 0, -2, -5, -5, -6, -5, -5, -5, -2};
static const EntityFunc bgobj_liftTable[] = {
    bgobj_lift_init, bgobj_lift_nop1, bgobj_lift_throw, bgobj_lift_nop3, PutObjWork,
};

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

// Takes hitType from em19_hitTypeTable by the object's type and sets a random time before the first peek.
void em19_init(Entity *e) {
    u8 type;
    u8 health;
    u16 pose;
    e->action = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em19_hitbox;
    type = e->parent->type;
    health = e->health;
    pose = em19_hitTypeTable[type];
    VARS(Vars_em19, e)->lastHealth = health;
    e->hitType = pose;
    VARS(Vars_em19, e)->moveTimer = (Random() & 0x1f) + 0x1e;
}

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
    UpdateAnimationFourFrames(e);
}

// Bytes of the bgobj work area after the shared Entity fields (0x68..0x6d).
typedef struct BgobjVars {
    u8 unk_00[0x68];
    u8 unk_68;
    u8 unk_69;
    u8 unk_6a;
    u8 unk_6b;
    u16 unk_6c;
} BgobjVars;

// bgobj_init (0x0203e59c): creates the child object (GetEnemyWork(0x19)) and links the two.
void bgobj_init(Entity *e) {
    Entity *child;

    child = GetEnemyWork(0x19);
    if (child == 0) {
        return;
    }
    EmPalamCopy(e, child);
    e->linkedEntity = 0;
    VARS(BgobjVars, e)->unk_68 = 0;
    VARS(BgobjVars, e)->unk_69 = 0;
    VARS(BgobjVars, e)->unk_6b = 0;
    VARS(BgobjVars, e)->unk_6c = 0;
    child->type = 2;
    child->parent = e;
    e->parent = child;
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->carryFlags = 0;
    InitAnimationForceUpdate(e, 0);
}

// Registers the object for carrying (RegisterCarryEntity) while it and the linked enemy are alive, otherwise removes
// it.
void bgobj_move(Entity *e) {
    if (e->health != 0 && e->parent->health != 0) {
        RegisterCarryEntity(e);
        return;
    }
    PutObjWork(e);
}

// Lifted state: runs the handler of the current step (subAction).
void bgobj_lift(Entity *e) {
    bgobj_liftTable[e->subAction](e);
}

// First step of being lifted: cuts the enemy's link to the object, puts the enemy in action 7 and throws it upwards.
void bgobj_lift_init(Entity *e) {
    e->subAction = 1;
    e->groundFxOffsetY = 2;
    if (e->parent->health == 0) {
        return;
    }
    e->parent->action = 7;
    e->parent->parent = 0;
    e->parent->zVelocity = 0x18000;
}

// Empty: step 1 has nothing to do while the object is held.
void bgobj_lift_nop1(Entity *e) {
}

// Thrown step: once the object is back on the ground (z is 0), spawns its break effect and removes it.
void bgobj_lift_throw(Entity *e) {
    if (e->z.HALF.HI == 0) {
        effectset(e);
        PutObjWork(e);
    }
}

// Empty: step 3 has nothing to do.
void bgobj_lift_nop3(Entity *e) {
}

// Keeps the linked object on top of the enemy: copies the position one unit further down and takes the height from
// bgobj_poscopyTable by animationState and frame. While the enemy is not drawn only the position is copied.
void bgobj_poscopy(Entity *e) {
    if (e->spriteSettings.draw != 0) {
        ObjPosCopyOfs32(e, e->parent, 0, 0x10000);
        e->parent->z.HALF.HI = bgobj_poscopyTable[(e->animationState << 1) + (e->frame & 1)];
    } else {
        ObjPosCopy(e, e->parent);
    }
}

// Starts a walk in the given direction: action 3, a random time from bgobj_moveTimerTable and animation 2.
void bgobj_moveset(Entity *e, u8 direction) {
    e->action = 3;
    e->direction = direction & 0x1f;
    e->timer = bgobj_moveTimerTable[Random() & 3];
    e->animationState = 2;
    InitAnimationForceUpdate(e, 2);
}

// The u16 at 0x70 is the wait counter; its meaning depends on the caller's Vars, so it is named here only.
typedef struct Vars_waitset {
    u8 unk_00[0x70];
    u16 waitTimer; // frames to wait, set to 0x3c
} Vars_waitset;

// Hides the enemy and starts a 60 frame wait (action 1).
void waitset(Entity *e) {
    e->action = 1;
    VARS(Vars_waitset, e)->waitTimer = 0x3c;
    e->spriteSettings.draw = 0;
}

// Sets action 5 and animation 3 of the entity. (Provisional name.)
void setActionAnim3(Entity *e) {
    e->action = 5;
    e->animationState = 3;
    InitAnimationForceUpdate(e, 3);
}

// Spawns the effect that belongs to e->type (effectset_effectTypes) at the position of e.
void effectset(Entity *e) {
    Entity *effect = GetSetWork(0xf, effectset_effectTypes[e->type], 0);
    if (effect != 0) {
        ObjPosCopy(e, effect);
    }
}
