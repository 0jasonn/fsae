#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em00.h"

// Actor em00, which walks, pauses and shoots.

void em00_normal(Entity *e);
void em00_knockback(Entity *e);
void em00_init(Entity *e);
void em00_move(Entity *e);
void em00_wait(Entity *e);
void em00_attack(Entity *e);

static const u8 em00_hitbox[] = {0, 0, 6, 3, 3, 6, 6, 6};
static const EntityFunc em00_actions[] = {
    em00_normal, em00_knockback, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const u8 em00_waitTimes[] = {30, 45, 60, 90};
static const u8 em00_moveTimes[] = {30, 45, 60, 75};
static const EntityFunc em00_normalActions[] = {em00_init, em00_move, em00_wait, em00_attack};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em00_anim0[] = {2, 16, 0, 0x40, 3, 16, 0, 0xc0, 8, 0};
static const u8 em00_anim1[] = {4, 16, 0, 0x40, 5, 16, 0, 0xc0, 8, 0};
static const u8 em00_anim2[] = {0, 16, 0, 0x40, 1, 16, 0, 0xc0, 8, 0};
static const u8 em00_anim3[] = {4, 16, 1, 0x40, 5, 16, 1, 0xc0, 8, 0};
static const u8 em00_anim4[] = {11, 4, 0, 0, 9, 16, 0, 0, 10, 4, 0, 1, 11, 4, 0, 0, 11, 255, 0, 0x80, 4, 0};
static const u8 em00_anim5[] = {14, 4, 0, 0, 12, 16, 0, 0, 13, 4, 0, 1, 14, 4, 0, 0, 14, 255, 0, 0x80, 4, 0};
static const u8 em00_anim6[] = {8, 4, 0, 0, 6, 16, 0, 0, 7, 4, 0, 1, 8, 4, 0, 0, 8, 255, 0, 0x80, 4, 0};
static const u8 em00_anim7[] = {14, 4, 1, 0, 12, 16, 1, 0, 13, 4, 1, 1, 14, 4, 1, 0, 14, 255, 1, 0x80, 4, 0};

static const s8 em00_tamaOffsets[] = {0, -6, 6, 0, 0, 6, -6, 0};
extern const u8 *const em00_anims[] = {
    em00_anim0, em00_anim1, em00_anim2, em00_anim3, em00_anim4, em00_anim5, em00_anim6, em00_anim7,
};

// Main of the actor: runs the state table for the entity.
void em00_main(Entity *e) {
    EnemyFunctionHandler(e, em00_actions);
}

// Normal state: runs the handler of the current action.
void em00_normal(Entity *e) {
    em00_normalActions[e->action](e);
}

// Knockback: runs the generic knockback with the actor table.
void em00_knockback(Entity *e) {
    GenericKnockback(e, em00_actions);
}

// Starts the actor: random subtimer, sprite bits, hitbox, first animation and the move info.
void em00_init(Entity *e) {
    e->action = 1;
    e->subtimer = (Random() & 0x3f) + 0xb4;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em00_hitbox;
    InitAnimationForceUpdate(e, 0);
    getmoveinfo(e);
}

// Walks: pauses when the timer of the leg ends, and attacks when the subtimer ends.
void em00_move(Entity *e) {
    e->subtimer -= 1;
    if (e->subtimer == 0) {
        e->action = 3;
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
        return;
    }
    e->timer -= 1;
    if (e->timer == 0) {
        e->action = 2;
        e->timer = em00_waitTimes[Random() & 3];
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Waits for the timer and then asks for the move info again.
void em00_wait(Entity *e) {
    e->timer -= 1;
    if (e->timer != 0) {
        return;
    }
    e->action = 1;
    getmoveinfo(e);
}

// Fires a shot (tama 4) when the animation says so; at its end pauses for 30 frames.
void em00_attack(Entity *e) {
    Entity *effect;

    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        e->frame = 0;
        effect = EmGetTama(e, 4, 0);
        if (effect == 0) {
            return;
        }
        effect->x.HALF.HI += em00_tamaOffsets[e->animationState * 2];
        effect->y.HALF.HI += em00_tamaOffsets[e->animationState * 2 + 1];
        effect->direction = e->direction;
        EnqueueSFX(0x2a);
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 2;
    e->timer = 0x1e;
    e->subtimer = (Random() & 0x3f) + 0xb4;
    InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
}

// Picks a random direction and animation for the move and starts the animation.
void getmoveinfo(Entity *e) {
    s32 dirBits;

    e->timer = em00_moveTimes[Random() & 3];
    dirBits = Random() & 0x18;
    e->direction = dirBits;
    e->animationState = dirBits >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}
