#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "actor/object/tama04_2.h"

// Actor tama04, a shot that is flicked back (hajiki) off walls and hits, and the small actor tama03.

extern const EntityFunc tama03_actions[]; // Tama03 action table, indexed by e->action
extern const EntityFunc tama04_normalActions[]; // tama04_normal action table, indexed by e->action
extern const EntityFunc tama04_actions[]; // Tama04 action table, indexed by GetObjNextFunction

// Tama03, 0x0207e5c0. Runs the action of the current state.
void Tama03(Entity *e) {
    tama03_actions[e->action](e);
}

// tama03_nop, 0x0207e5dc. Does nothing.
void tama03_nop(void) {
}

// tama03_nop2, 0x0207e5e0. Does nothing.
void tama03_nop2(void) {
}

// Tama04, 0x0207e5e4. Runs the state of the kind returned by GetObjNextFunction.
void Tama04(Entity *e) {
    tama04_actions[GetObjNextFunction()](e);
}

// tama04_normal, 0x0207e60c. Runs the current action.
void tama04_normal(Entity *e) {
    tama04_normalActions[e->action](e);
}

// tama04_damage, 0x0207e628. Removes the object when it is marked as dead (contact flag 0x80), otherwise starts the
// hajiki (flick) motion with the saved base direction.
void tama04_damage(Entity *e) {
    if (e->contactFlags == 0x80) {
        PutObjWork(e);
        return;
    }
    e->direction = e->knockbackDirection;
    tama04_hajikiInit(e);
}

// Starts the actor in the next action: 2 pixels up, with shadow, hit box and animation.
void tama04_init(Entity *e) {
    e->action = e->action + 1;
    e->z.HALF.HI = e->z.HALF.HI - 2;
    e->groundFxOffsetY = 2;
    e->animIndex = 0;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->hitbox = tama04_hitbox;
    InitAnimationForceUpdate(e, 0);
}

// Animates and moves. When the move is stopped, removes the actor (wall flags 0xffff) or turns it back and starts the
// flick.
void tama04_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (tamaMove3(e) == 0) {
        if (e->wallFlags == 0xffff) {
            PutObjWork(e);
        } else {
            ReflectDirection(e, e->wallFlags);
            tama04_hajikiInit(e);
        }
    } else {
        UpdateCollisionLayer(e);
    }
}

// tama04_hajiki, 0x0207e700. Moves the flying actor with gravity and removes it when it lands.
void tama04_hajiki(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    PutObjWork(e);
}

// tama04_hajikiInit, 0x0207e734. Starts the flick: action 2 with speed 0x40 and a rising z velocity; plays SFX 0x233.
void tama04_hajikiInit(Entity *e) {
    e->action = 2;
    e->speed = 0x40;
    e->zVelocity = 0x14000;
    e->statusFlags = e->statusFlags & 0x7f;
    EnqueueSFX(0x233);
}
