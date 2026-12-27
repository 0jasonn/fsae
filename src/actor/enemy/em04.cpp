#include "engine/functions.h"
#include "actor/enemy/em03.h"
#include "global.h"
#include "actor/enemy/em04_move.h"

// The end of em03 (letting go of a player, em03_release and aibou_check), actor em04, which walks around and dashes at
// a player in line with it, and the shared entry points of em05.

// Hops away after letting go of a player and plays the landing animation when it reaches the ground.
void em03_release(Entity *e) {
    ProcessMovement0(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    e->action = 5;
    e->speed -= 0x40;
    e->drawFlags.sortPriority = 2;
    InitAnimationForceUpdate(e, 4);
}

// When one of a pair of partners (aibou) with type2 1 dies or gives up, clears its spawnSlot and unpairs the other, so
// that only the remaining one still counts for the spawner.
void aibou_check(Entity *e) {
    if (e->linkedEntity == 0) {
        return;
    }
    Entity *parentEntity = e->parent;
    if (parentEntity == 0) {
        return;
    }
    if (e->type2 == 1) {
        e->spawnSlot = 0;
        parentEntity->type2 = 0;
    }
}

// Per-frame update: runs the handler for the enemy's condition (em04_actions).
void em04_main(Entity *e) {
    EnemyFunctionHandler(e, em04_actions);
}

// Normal condition: runs the handler of the current action.
void em04_normal(Entity *e) {
    em04_normalActions[e->action](e);
}

// Damage handler: a hit during the dash ends it (with a pause of 20 frames before the next one), then the shared
// knockback runs.
void em04_damage(Entity *e) {
    if (e->action == 3) {
        e->action = 1;
        e->speed = 0x80;
        e->subtimer = 0x14;
    }
    GenericKnockback(e, em04_actions);
}

// Sets up picture and hitbox.
void em04_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em04_hitbox;
    InitAnimationForceUpdate(e, 0);
    e->animationState = 0;
    e->action++;
}

// Picks one of the four main directions and a walking time of 60 to 108 frames.
void em04_getdir(Entity *e) {
    e->action++;
    e->timer = (Random() & 0x30) + 0x3c;
    e->direction = Random() & 0x18;
    u8 anim = EmCharDir4(e->direction);
    if (anim == e->animationState) {
        return;
    }
    e->animationState = anim;
    InitAnimationForceUpdate(e, anim);
}

// Walks until the timer runs out, then picks a new direction. When the pause after a dash is over and a player is in
// line with it, stops for 16 frames and dashes at speed 0x1a0.
void em04_move(Entity *e) {
    if (e->subtimer == 0) {
        u32 bits = CheckPlayerInLine(e, 0xc);
        if (bits & 0x80) {
            e->action = 3;
            e->timer = 0x10;
            e->speed = 0x1a0;
            e->direction = bits & 0x18;
            e->animationState = e->direction >> 3;
            InitAnimationForceUpdate(e, e->animationState + 4);
            return;
        }
    } else {
        e->subtimer -= 1;
    }
    if (e->timer == 0) {
        e->action = 1;
        return;
    }
    e->timer -= 1;
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// After the start delay dashes until it cannot move any more, then walks again; the next dash is possible after 20
// frames.
void em04_dush(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (ProcessMovement0(e) != 0) {
        return;
    }
    e->action = 1;
    e->speed = 0x80;
    e->subtimer = 0x14;
    InitAnimationForceUpdate(e, e->animationState);
}

// Per-frame update of em05: runs the handler for the enemy's condition (em05_actions).
void em05_main(Entity *e) {
    EnemyFunctionHandler(e, em05_actions);
}

// Normal condition: runs the handler of the current action from the table of this type.
void em05_normal(Entity *e) {
    em05_typeActions[e->type][e->action](e);
}
