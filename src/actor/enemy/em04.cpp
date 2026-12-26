#include "engine/functions.h"
#include "actor/enemy/em03.h"
#include "global.h"
#include "actor/enemy/em04_move.h"

// Actor em04: em03_release, aibou_check, em04_main, em04_normal, em04_damage, em04_init, em04_getdir, em04_move,
// em04_dush, em05_main, em05_normal.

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

void em04_main(Entity *e) {
    EnemyFunctionHandler(e, em04_actions);
}

void em04_normal(Entity *e) {
    em04_normalActions[e->action](e);
}

void em04_damage(Entity *e) {
    if (e->action == 3) {
        e->action = 1;
        e->speed = 0x80;
        e->subtimer = 0x14;
    }
    GenericKnockback(e, em04_actions);
}

void em04_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em04_hitbox;
    InitAnimationForceUpdate(e, 0);
    e->animationState = 0;
    e->action++;
}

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

void em05_main(Entity *e) {
    EnemyFunctionHandler(e, em05_actions);
}

void em05_normal(Entity *e) {
    em05_typeActions[e->type][e->action](e);
}
