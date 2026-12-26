#include "engine/functions.h"
#include "actor/enemy/em26.h"
#include "global.h"
#include "actor/enemy/em27.h"

// Actor em27: Em27, em27_normal, em27_damage, em27_die, em27_init, em27_move, cbubbleReset, Em28.

void Em27(Entity *e) {
    func_02084700(e);
    em27_mainTable[GetNextFunction(e)](e);
}

void em27_normal(Entity *e) {
    em27_normalTable[e->action](e);
}

void em27_damage(Entity *e) {
    GenericKnockback(e, em27_mainTable);
}

void em27_die(Entity *e) {
    cbubbleReset(e);
    EmDie(e);
}

// em27_init (0x02040e44): initialises the bubble actor (em27).
void em27_init(Entity *e) {
    e->action = 1;
    e->groundFxOffsetY = 3;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->z.HALF.HI = -2;
    e->hitbox = em27_hitbox;
    V(e)->lifeTimer = 0x12c;
    InitAnimationForceUpdate(e, 1);
}

void em27_move(Entity *e) {
    ProcessMovement2Reflect(e);
    UpdateAnimationSingleFrame(e);
    V(e)->lifeTimer--;
    if (V(e)->lifeTimer == 0) {
        cbubbleReset(e);
        PutObjWork(e);
        return;
    }
    if (V(e)->lifeTimer >= 0x2d) {
        return;
    }
    e->spriteSettings.draw ^= 1;
}

void cbubbleReset(Entity *e) {
    if (e->parent != NULL) {
        e->parent->parent = NULL;
        return;
    }
    BubbleReset(e);
}

void Em28(Entity *e) {
    EnemyFunctionHandler(e, em28_actions);
}
