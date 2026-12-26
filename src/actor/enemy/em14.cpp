#include "engine/functions.h"
#include "actor/enemy/em14.h"
#include "global.h"
// Renames (renames.txt): em14_damage -> em14_damage, em14_targetInit -> em14_targetInit

void Em14(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em14_stateTable);
}

void em14_normal(Entity *e) {
    em14_actionTable[e->action](e);
}

void em14_damage(Entity *e) {
    GenericKnockback(e, em14_stateTable);
}

void em14_stop(Entity *e) {
    func_02084f54(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

void em14_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (u16)((e->timer + 1) * 30);
    e->groundFxOffsetY = 5;
    e->hitbox = em14_hitbox;
}

void em14_targetInit(Entity *e) {
    e->action = 2;
    WizGetTarget(e);
}

void em14_getpos_03c8c0(Entity *e) {
    if (!em14_getpos_03cbe4(e)) {
        return;
    }
    e->action = 3;
    e->timer = 0x10;
    SoundReqClipped(e, 0x5c);
}

void em14_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpAppear(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    e->statusFlags |= 0x80;
}

void em14_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    Entity *tama = GetTamaWork(5);
    if (tama == NULL) {
        e->timer++;
        return;
    }
    tama->type = 2;
    tama->direction = e->direction;
    tama->parent = e;
    e->action = 5;
    e->timer = 0x3c;
    InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
}

void em14_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

void em14_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpVanish(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 7;
    V(e)->waitTimer = V(e)->waitFrames;
    e->spriteSettings.draw = 0;
}

void em14_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer == 0) {
        e->action = 1;
    }
}
