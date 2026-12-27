#include "engine/functions.h"
#include "global.h"
#include "actor/object/set38.h"
#include "actor/object/setdisp.h"
#include "engine/irq.h"

// Actor set38: a pedestal (type 0) and the object that stands on it and can be carried (type 1). The area mask bit of
// the type is set while the object is on the pedestal.

// Runs the handler of the current action.
void Set38(Entity *e) {
    set38Table[e->action](e);
}

// Sets up a pedestal or, with type2 not 0, the carried object. With type bit 7 the pedestal starts occupied: it spawns
// the object and sets the area mask bit.
void set38_init(Entity *e) {
    Entity *child;

    if (e->type & 0x80) {
        child = GetSetWork(0x38, 0, 1);
        if (child != NULL) {
            ObjPosCopy(e, child);
            set38_child = child;
            e->child = child;
            child->parent = e;
        } else {
            PutObjWork(e);
            return;
        }
        em12_typeMasks[e->areaIndex] |= flagBits[e->type & 0x1f];
    } else {
        if (e->type2 == 0) {
            RegisterInteractEntity(e);
        }
    }

    VARS(Vars_Set38, e)->typeMask = flagBits[e->type & 0x1f];
    e->type = (e->type2 != 0);
    if (e->type == 0) {
        e->hitbox = set38Hitbox;
    } else {
        e->spriteSettings.draw = 1;
        e->timer = 0xf;
        e->carryFlags = 0;
        InitAnimationForceUpdate(e, 1);
    }
    e->action++;
}

// Pedestal: keeps the area mask bit while the object is on it and takes it back from a player who touches the pedestal
// with it in hand. Object: becomes liftable after a delay and animates.
void set38_move(Entity *e) {
    Vars_Set38 *v = VARS(Vars_Set38, e);
    Entity *link;

    if (e->type == 0) {
        if (set38_child != NULL && e->child == set38_child) {
            em12_typeMasks[e->areaIndex] |= v->typeMask;
            return;
        }
        em12_typeMasks[e->areaIndex] &= ~v->typeMask;
        if (e->interactPlayer == 0) {
            return;
        }
        link = playerWork[e->interactPlayer - 1].entity;
        if (AssignObj(VARS(Vars_Carrier, link)->carried) != 0) {
            if (VARS(Vars_Carrier, link)->carried->child == set38_child) {
                set38_child->action = 3;
                set38_child->timer = 2;
                e->child = set38_child;
                set38_child->parent = e;
                UnregisterInteractEntity(e);
            }
        }
        playerWork[e->interactPlayer - 1].facingLock &= 0x7f;
        e->interactPlayer = 0;
    } else {
        if (e->timer != 0) {
            e->timer--;
        } else {
            RegisterCarryEntity(e);
        }
        UpdateAnimationSingleFrame(e);
        if (e->frame & 0x80) {
            InitAnimationForceUpdate(e, 1);
            e->frameDuration = (Random() & 0xf0) + 1;
        }
    }
}

// Runs the handler of the current carry step (subAction).
void set38_lift(Entity *e) {
    set38LiftTable[e->subAction](e);
}

// Takes the object off its pedestal and starts the carried animation.
void heart_throw_init(Entity *e) {
    e->parent->child = NULL;
    RegisterInteractEntity(e->parent);
    InitAnimationForceUpdate(e, 0);
    e->subAction++;
}

// Empty: nothing to do in this carry step.
void heart_throw_nop(Entity *e) {
}

// In flight: ends the throw once z is 0, and keeps the timer of the parent at 2.
void heart_throw_throw(Entity *e) {
    if (e->z.HALF.HI == 0) {
        heart_throw_end(e);
    }
    e->parent->timer = 2;
}

// Hides the object (with an effect unless it is over a hazard) and lets set38_put bring it back after 30 frames.
void heart_throw_end(Entity *e) {
    if (GetTileHazardType(e) == 0) {
        EffectSet(e, 0xd, 0);
    }
    e->spriteSettings.draw = 0;
    e->action = 3;
    e->timer = 0x1e;
}

// Ends the throw, as heart_throw_end does.
void heart_throw_finish(Entity *e) {
    heart_throw_end(e);
}

// Blinks the object on its pedestal until the timer ends, then links them again, sets the area mask bit and returns to
// set38_move.
void set38_put(Entity *e) {
    u8 held;
    u8 timer;
    u8 sfxTimer;

    ObjPosCopy(e->parent, e);
    held = 1;
    InitAnimationForceUpdate(e, held);
    if ((frameState.frameCount & 1) == 0) {
        held = 0;
    }
    e->spriteSettings.draw = held;
    timer = e->timer;
    e->timer = timer - 1;
    if (timer != 0) {
        return;
    }
    e->parent->child = e;
    em12_typeMasks[e->parent->areaIndex] |= VARS(Vars_Set38, e->parent)->typeMask;
    UnregisterInteractEntity(e->parent);
    e->spriteSettings.draw = 1;
    e->action = 1;
    e->subAction = 0;
    sfxTimer = 0xf;
    e->timer = sfxTimer;
    EnqueueSFX(0x23c - sfxTimer);
}
