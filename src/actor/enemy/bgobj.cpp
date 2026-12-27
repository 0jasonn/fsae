#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/bgobj_6.h"
#include "actor/enemy/bgobj.h"

// Actor bgobj: an object that can be lifted and that is linked to an enemy of id 0x19 (em19). The enemy (kept in
// parent) moves it, and the object breaks into an effect once it has been thrown.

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
