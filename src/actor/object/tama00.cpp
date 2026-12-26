#include "engine/functions.h"
#include "ui/stagesel_common.h"

// tama00.cpp: 0x0207c7c8 .. 0x0207c974, 7 functions. Address -> name:
//   0x0207c7c8 Tama00, 0x0207c7f0 tama00_normal, 0x0207c80c tama00_damage, 0x0207c834 tama00_init,
//   0x0207c898 tama00_move, 0x0207c8f8 tama00_hajiki, 0x0207c92c tama00_hajikiInit

// Tama00 actor family. Address -> name (original names from symbols.txt):
//   0x0207c7c8 Tama00, 0x0207c7f0 tama00_normal, 0x0207c80c tama00_damage

extern const EntityFunc tama00_actions[]; // Tama00 action table (indexed by the value of func_02085294)
extern const EntityFunc tama00_normalActions[]; // tama00_normal action table, indexed by e->action

// Tama00, 0x0207c7c8. Runs the state of the kind returned by func_02085294.
void Tama00(Entity *e) {
    tama00_actions[func_02085294()](e);
}

// tama00_normal, 0x0207c7f0. Runs the current action.
void tama00_normal(Entity *e) {
    tama00_normalActions[e->action](e);
}

// tama00_damage, 0x0207c80c. Removes the object when it is marked as dead (contact flag 0x80), otherwise starts the
// hajiki (flick) motion with the saved base direction.
void tama00_damage(Entity *e) {
    if (e->contactFlags == 0x80) {
        PutObjWork(e);
        return;
    }
    e->direction = e->knockbackDirection;
    tama00_hajikiInit(e);
}

extern const u8 tama00_hitbox[]; // hitbox of the tama00 actor

// Tama00 projectile, init. Address -> name:
//   0x0207c834 tama00_init (original name)

// Starts the actor: next action, one step up, animation from the direction.
void tama00_init(Entity *e) {
    u32 settings;
    u32 newSettings;
    u8 anim;
    u8 action;
    s16 z;
    settings = *(u32 *)&e->spriteSettings;
    settings = (settings & ~3) | 1;
    anim = e->direction;
    action = e->action;
    e->action = action + 1;
    newSettings = (settings & ~0x30) | 0x10;
    z = e->z.HALF.HI;
    e->z.HALF.HI = z - 2;
    e->groundFxOffsetY = 2;
    e->animIndex = 0;
    *(u32 *)&e->spriteSettings = newSettings;
    e->hitbox = tama00_hitbox;
    anim = (u8)(anim >> 4);
    InitAnimationForceUpdate(e, anim);
}

// Tama00 actor family. Address -> name (original names from symbols.txt):
//   0x0207c898 tama00_move, 0x0207c8f8 tama00_hajiki, 0x0207c92c tama00_hajikiInit

// tama00_move, 0x0207c898. Moves the animation and checks the wall flags: 0xffff removes the actor, another value
// (a wall) starts the flick motion, zero only runs the common update.
void tama00_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    func_0208b668(e);
    if (e->wallFlags != 0) {
        if (e->wallFlags == 0xffff) {
            PutObjWork(e);
            return;
        }
        ReflectDirection(e, e->wallFlags);
        tama00_hajikiInit(e);
        UpdateCollisionLayer(e);
        return;
    }
    UpdateCollisionLayer(e);
}

// tama00_hajiki, 0x0207c8f8. Flick motion: moves, animates and removes the actor when it stops.
void tama00_hajiki(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    PutObjWork(e);
}

// tama00_hajikiInit, 0x0207c92c. Starts the flick motion with the animation of the direction.
void tama00_hajikiInit(Entity *e) {
    e->action = 2;
    e->speed = 0x40;
    e->zVelocity = 0x14000;
    e->statusFlags = e->statusFlags & 0x7f;
    InitAnimationForceUpdate(e, (u8)((e->direction >> 4) + 2));
    EnqueueSFX(0x1d);
}
