#include "engine/functions.h"
#include "actor/enemy/em15.h"
#include "global.h"

// Actor em15, a wizzrobe that appears near the chosen player, shoots and warps away.

// Per-frame update: clears unk_6b when entryFlag is 1, then runs the handler for the enemy's condition.
void Em15(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em15_stateTable);
}

// Normal condition: runs the handler of the current action.
void em15_normal(Entity *e) {
    em15_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em15_damage(Entity *e) {
    GenericKnockback(e, em15_stateTable);
}

// Stun handler: runs the shared stun code and puts the height back to 2 when the stun is over.
void em15_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

// Sets the hidden time to 30 frames for each step of timer plus one, and the hitbox.
void em15_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (u16)((e->timer + 1) * 30);
    e->groundFxOffsetY = 5;
    e->hitbox = em15_hitbox;
}

// Chooses the player to attack (WizGetTarget).
void em15_targetInit(Entity *e) {
    e->action = 2;
    WizGetTarget(e);
}

// Waits until a free spot near the target is found, then starts to appear.
void em15_getpos_03cd90(Entity *e) {
    if (!em15_getpos_03cf18(e)) {
        return;
    }
    e->action = 3;
    e->timer = 0x10;
    SoundReqClipped(e, 0x5c);
}

// Warp-in effect, then it can be hit and gets ready to shoot.
void em15_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpAppear(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    e->statusFlags |= 0x80;
}

// After 16 frames shoots (tama 5, type 3, aimed 3 direction steps to the side), retrying while no object is free.
void em15_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    Entity *tama = GetTamaWork(5);
    if (tama == NULL) {
        e->timer++;
        return;
    }
    tama->type = 3;
    tama->direction = (e->direction - 3) & 0x1f;
    tama->parent = e;
    e->action = 5;
    e->timer = 0x69;
    InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
}

// Waits 105 frames after the shot, then starts to warp away.
void em15_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

// Warp-out effect, then stays hidden for waitFrames.
void em15_vanish(Entity *e) {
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
void em15_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer == 0) {
        e->action = 1;
    }
}
