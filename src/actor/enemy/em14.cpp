#include "engine/functions.h"
#include "actor/enemy/em14.h"
#include "global.h"

// Actor em14, a wizzrobe that appears beside the chosen player, shoots and warps away.

// Per-frame update: clears unk_6b when entryFlag is 1, then runs the handler for the enemy's condition.
void Em14(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em14_stateTable);
}

// Normal condition: runs the handler of the current action.
void em14_normal(Entity *e) {
    em14_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em14_damage(Entity *e) {
    GenericKnockback(e, em14_stateTable);
}

// Stun handler: runs the shared stun code and puts the height back to 2 when the stun is over.
void em14_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

// Sets the hidden time to 30 frames for each step of timer plus one, and the hitbox.
void em14_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (u16)((e->timer + 1) * 30);
    e->groundFxOffsetY = 5;
    e->hitbox = em14_hitbox;
}

// Chooses the player to attack (WizGetTarget).
void em14_targetInit(Entity *e) {
    e->action = 2;
    WizGetTarget(e);
}

// Waits until a free spot beside the target is found, then starts to appear.
void em14_getpos_03c8c0(Entity *e) {
    if (!em14_getpos_03cbe4(e)) {
        return;
    }
    e->action = 3;
    e->timer = 0x10;
    SoundReqClipped(e, 0x5c);
}

// Warp-in effect, then it can be hit and gets ready to shoot.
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

// After 16 frames shoots (tama 5, type 2), retrying while no object is free.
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

// Waits 60 frames after the shot, then starts to warp away.
void em14_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

// Warp-out effect, then stays hidden for waitFrames.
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

// Waits while hidden, then starts over.
void em14_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer == 0) {
        e->action = 1;
    }
}
