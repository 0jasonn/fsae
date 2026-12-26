#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em18_units.h"
#include "actor/enemy/em18_2.h"
#include "types.h"
#include "engine/player.h"
#include "actor/enemy/delprt.h"
#include "actor/enemy/em18_getdir.h"

// Actor em18: Em18, em18_normal, em18_knockback, em18_die, em18_encntdie, em18_type0, em18_type0_init, type0_rockon,
// em18_type0_move, em18_init, em18_move, delprtInfo, getdir, type0rockonSet.

// Entry of the actor: type 0 runs its own handler, the other types pick the state from the dispatch table and set
// the sprite fields oamPriority and drawList.
void Em18(Entity *e) {
    if (e->type != 0) {
        func_02084700(e);
        data_020d2968[GetNextFunction(e)](e);
        ResolveCollisionLayer(e);
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.drawList = 1;
    } else {
        em18_type0(e);
    }
}

void em18_normal(Entity *e) {
    em18_actionTable[e->action](e);
}

// Knockback: passes the entity to the generic knockback with the em18 table.
void em18_knockback(Entity *e) {
    GenericKnockback(e, data_020d2968);
}

void em18_die(Entity *e) {
    delprtInfo(e);
    EmDie(e);
}

void em18_encntdie(Entity *e) {
    delprtInfo(e);
    func_02084a20(e);
}

void em18_type0(Entity *e) {
    em18_type0Table[e->action](e);
}

// Setup of type 0: takes four free objects as its children (types 0 to 3), links them to the actor, registers them
// in list 4 and starts the rock-on state.
void em18_type0_init(Entity *e) {
    Entity *c0;
    Entity *c1;
    Entity *c2;
    Entity *c3;

    c0 = GetObjWork();
    if (c0 == NULL) {
        return;
    }
    c1 = GetObjWork2(c0);
    if (c1 == NULL) {
        return;
    }
    c2 = GetObjWork2(c1);
    if (c2 == NULL) {
        return;
    }
    c3 = GetObjWork2(c2);
    if (c3 == NULL) {
        return;
    }
    e->type2 = 0xf;
    e->layer |= 0xc000;
    e->hitbox = em06_hitbox;
    c0->objKind = 3;
    c1->objKind = 3;
    c2->objKind = 3;
    c3->objKind = 3;
    c0->objId = 0x18;
    c1->objId = 0x18;
    c2->objId = 0x18;
    c3->objId = 0x18;
    c0->type = 1;
    c1->type = 1;
    c2->type = 1;
    c3->type = 1;
    c0->type2 = 0;
    c1->type2 = 1;
    c2->type2 = 2;
    c3->type2 = 3;
    c0->parent = e;
    c1->parent = e;
    c2->parent = e;
    c3->parent = e;
    EmPalamCopy(e, c0);
    EmPalamCopy(e, c1);
    EmPalamCopy(e, c2);
    EmPalamCopy(e, c3);
    RegistObjWork(4, c0);
    RegistObjWork(4, c1);
    RegistObjWork(4, c2);
    RegistObjWork(4, c3);
    type0rockonSet(e);
}

// Rock-on state of type 0: keeps a child (from the free slots of the players when none is set) and turns the actor
// to face it, then moves on to the state of em18_type0_move after the timer.
void type0_rockon(Entity *e) {
    e->child = FindTargetInRange(e, 0x50, 0x40);
    e->timer--;
    if (e->timer != 0) {
        if (e->child == NULL) {
            return;
        }
    }
    if (e->child == NULL) {
        e->child = playerWork[Random() % gameState.playerCount].entity;
    }
    e->action = 2;
    e->timer = 0xf;
    e->subtimer = 0x3c;
    e->direction = GetFacingDirection(e, e->child);
}

// Move of type 0: counts the sub timer down (rock-on state again at zero), drops the actor when its type2 is 0, and
// turns the child towards the actor every 0xf frames.
void em18_type0_move(Entity *e) {
    e->subtimer--;
    if (e->subtimer != 0) {
        if (e->type2 != 0) {
            e->timer--;
            if (e->timer == 0) {
                e->timer = 0xf;
                e->direction = GetDirectionToEntity(e, e->child);
            }
            ProcessMovement1Reflect(e);
        } else {
            PutObjWork(e);
        }
    } else {
        type0rockonSet(e);
    }
}

// Init: sprite bit b0, no animation offset, the em18 hitbox, action 1, a new direction and animation 0.
void em18_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = em06_hitbox;
    e->action = 1;
    getdir(e);
    InitAnimationForceUpdate(e, 0);
}

// Move: when the frame has bit 0x80 set, a new direction and animation 0 are chosen, otherwise the normal move step
// runs. The height follows the animation frame.
void em18_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        getdir(e);
        InitAnimationForceUpdate(e, 0);
    } else {
        ProcessMovement1Reflect(e);
    }
    e->z.HALF.HI = em18_heightTable[e->frame];
}

void delprtInfo(Entity *e) {
    e->parent->type2 ^= (u8)flagBits[e->type2];
}

// Both branches are written out: the compiler merges their identical tails.
void getdir(Entity *e) {
    u8 facing;

    if (VARS(Vars_Em18Turn, e)->turnFlag != 0) {
        facing = GetFacingDirection(e, e->parent);
        e->direction = (facing + getdir_offsetTable[Random() & 0xf]) & 0x1f;
    } else {
        facing = GetFacingDirection(e, e->parent);
        e->direction = (facing + getdir_offsetTable[Random() & 0x3]) & 0x1f;
    }
    VARS(Vars_Em18Turn, e)->turnFlag ^= 1;
}

void type0rockonSet(Entity *e) {
    e->action = 1;
    e->timer = gameState.playerCount;
    e->child = 0;
}
