#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"

// Actor em02: an enemy that hops about in the four directions, sometimes sinks out of sight and comes up again, and
// divides (em02_div) when it is hurt and survives.

typedef struct Vars_02030790 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 lastHealth; // health seen at the last hit check
} Vars_02030790;

void em02_normal(Entity *e);
void em02_damage(Entity *e);
void em02_init(Entity *e);
void em02_wait(Entity *e);
void em02_move(Entity *e);
void em02_vanish(Entity *e);
void em02_vwait(Entity *e);
void em02_appear(Entity *e);
void em02_div(Entity *e);

static const EntityFunc em02_actions[] = {em02_normal, em02_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const EntityFunc em02_normalActions[] = {
    em02_init, em02_wait, em02_move, em02_vanish, em02_vwait, em02_appear, em02_div,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em02_anim0[] = {0, 9, 0, 0, 1, 9, 0, 0, 2, 9, 0, 0x80, 0xc, 0};
static const u8 em02_anim1[] = {
    10, 8, 0, 0, 11, 8, 0, 0, 12, 8, 0, 0, 13, 8, 0, 0, 14, 8, 0, 0, 15, 8, 0, 1,
    16, 8, 0, 1, 0, 255, 0, 0x80, 4, 0,
};
static const u8 em02_anim2[] = {
    17, 8, 0, 0, 18, 8, 0, 0, 19, 8, 0, 0, 20, 8, 0, 0, 21, 8, 0, 0, 22, 8, 0, 1,
    23, 8, 0, 1, 0, 255, 0, 0x80, 4, 0,
};
static const u8 em02_anim3[] = {
    3, 8, 0, 0, 4, 8, 0, 0, 5, 8, 0, 0, 6, 8, 0, 0, 7, 8, 0, 0, 8, 8, 0, 1,
    9, 8, 0, 1, 0, 255, 0, 0x80, 4, 0,
};
static const u8 em02_anim4[] = {
    17, 8, 1, 0, 18, 8, 1, 0, 19, 8, 1, 0, 20, 8, 1, 0, 21, 8, 1, 0, 22, 8, 1, 1,
    23, 8, 1, 1, 0, 255, 1, 0x80, 4, 0,
};
static const u8 em02_anim5[] = {
    17, 9, 0, 0, 25, 9, 0, 0, 26, 9, 0, 0, 27, 9, 0, 1, 28, 9, 0, 0, 29, 9, 0, 0,
    30, 9, 0, 0, 30, 255, 0, 0x80, 4, 0,
};
static const u8 em02_anim6[] = {
    30, 9, 0, 0, 29, 9, 0, 0, 28, 9, 0, 0, 27, 9, 0, 1, 26, 9, 0, 0, 25, 9, 0, 0,
    17, 9, 0, 0, 0, 255, 0, 0x80, 4, 0,
};
extern const u8 *const em02_anims[] = {
    em02_anim0, em02_anim1, em02_anim2, em02_anim3, em02_anim4, em02_anim5, em02_anim6,
};

static const u8 em02_hitbox[] = {0, 1, 6, 3, 3, 4, 4, 3};

// Per-frame update: runs the handler for the enemy's condition (em02_actions).
void em02_main(Entity *e) {
    EnemyFunctionHandler(e, em02_actions);
}

// Normal condition: runs the handler of the current action.
void em02_normal(Entity *e) {
    em02_normalActions[e->action](e);
}

// Damage handler: if the enemy is still alive but lost health, it starts to divide (action 6), otherwise the shared
// knockback runs.
void em02_damage(Entity *e) {
    if (e->health != 0 && VARS(Vars_02030790, e)->lastHealth != e->health) {
        e->action = 6;
        return;
    }
    GenericKnockback(e, em02_actions);
}

// Sets up picture and hitbox, remembers the health and starts a random wait.
void em02_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em02_hitbox;
    InitAnimationForceUpdate(e, 0);
    e->action++;
    e->timer = (Random() + 0x1e) & 0x3c;
    VARS(Vars_02030790, e)->lastHealth = e->health;
}

// When the wait is over, picks one of the four main directions and moves that way for 72 frames.
void em02_wait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    e->timer = 0x48;
    e->direction = Random() & 0x18;
    InitAnimationForceUpdate(e, (e->direction >> 3) + 1);
}

// Moves only while the animation shows frame 0. Afterwards it mostly goes back to waiting, one time in eight it starts
// to vanish.
void em02_move(Entity *e) {
    if (--e->timer != 0) {
        if (e->frame == 0) {
            LinearMoveUpdate(e);
        }
        UpdateAnimationSingleFrame(e);
        return;
    }
    if (Random() & 7) {
        e->action--;
        e->timer = (Random() + 0x1e) & 0x3c;
        InitAnimationForceUpdate(e, 0);
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 5);
}

// Plays the vanishing animation: at frame 1 hits are switched off (bit 7 of statusFlags), at the end it is hidden for
// 120 frames.
void em02_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        return;
    }
    if (e->frame == 1) {
        e->statusFlags &= 0x7f;
        return;
    }
    e->action++;
    e->timer = 0x78;
    e->spriteSettings.draw = 0;
}

// Waits while hidden, then starts the appear animation.
void em02_vwait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 6);
}

// Plays the appear animation, switching hits back on, then returns to waiting.
void em02_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        return;
    }
    if (e->frame == 1) {
        e->statusFlags |= 0x80;
        return;
    }
    e->action = 1;
    e->timer = (Random() + 0x1e) & 0x3c;
    InitAnimationForceUpdate(e, 0);
}
