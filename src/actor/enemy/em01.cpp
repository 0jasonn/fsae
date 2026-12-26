#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em01_move.h"

// Actor em01: Em01, em01_normal, em01_init, em01_wait, em01_move, em01_slowdown, em01_stop, dirSeqSet.

extern EntityFunc em01_actions[];
extern EntityFunc em01_normalActions[];
extern const u8 em01_hitbox[];

void dirSeqSet(Entity *e);

void Em01(Entity *e) {
    func_02084700(e);
    em01_actions[GetNextFunction(e)](e);
    ResolveCollisionLayer(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
}

void em01_normal(Entity *e) {
    em01_normalActions[e->action](e);
}

void em01_init(Entity *e) {
    u8 nextAction;

    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em01_hitbox;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
    nextAction = e->action + 1;
    e->timer = 0x3c;
    e->action = nextAction;
}

void em01_wait(Entity *e) {
    u8 direction;
    u8 animState;
    u8 nextAction;

    if (--e->timer != 0) {
        return;
    }
    e->timer = (Random() & 0x70) + 0x4b;
    direction = Random() & 0x1f;
    animState = direction >> 4;
    e->direction = direction;
    e->animationState = animState;
    InitAnimationForceUpdate(e, e->animationState);
    nextAction = e->action + 1;
    e->speed = 0xe0;
    e->action = nextAction;
}

void em01_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        if ((e->timer & 0xf) == 0) {
            u8 turn = em01_turnAmountTable[Random() & 3];
            e->direction = (e->direction + turn) & 0x1f;
            if (turn != 0) {
                dirSeqSet(e);
            }
        }
        if (ProcessMovement1Reflect(e) != 0) {
            dirSeqSet(e);
        }
    } else {
        e->timer = 0x3c;
        e->action++;
    }
}

// Slowing down before the stop: when the timer runs out switches to the next action (stop pose), otherwise reduces the
// speed down to 0x10 and changes direction when the way is blocked.
void em01_slowdown(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->action++;
        InitAnimationForceUpdate(e, e->animationState + 2);
        return;
    }
    if (e->speed > 0x10) {
        e->speed -= 2;
    }
    if (ProcessMovement1Reflect(e) == 0) {
        return;
    }
    dirSeqSet(e);
}

void em01_stop(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0x80) {
        e->timer = 0x3c;
        e->action = 1;
    }
}

void dirSeqSet(Entity *e) {
    u8 animState = EmCharDir2(e->direction);

    if (animState == 0xff || animState == e->animationState) {
        return;
    }
    e->animationState = animState;
    InitAnimationForceUpdate(e, animState);
}
