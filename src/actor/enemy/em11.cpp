#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"

// Actor em11: waits and then jumps at a player.

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em11_anim0[] = {0, 15, 0, 0x40, 1, 6, 0, 0x40, 2, 9, 0, 0xc0, 0xc, 0};
static const u8 em11_anim1[] = {0, 20, 0, 0, 3, 20, 0, 0, 0, 6, 0, 0, 4, 20, 0, 0, 4, 255, 0, 0x80};
static const u8 em11_anim2[] = {1, 3, 0, 0, 2, 6, 0, 0, 2, 255, 0, 0x80};
static const u8 em11_anim3[] = {5, 26, 0, 0, 6, 255, 0, 0x80};
static const u8 em11_anim4[] = {1, 3, 0, 0, 2, 3, 0, 0, 2, 255, 0, 0x80};
extern const u8 *const em11_anims[] = {em11_anim0, em11_anim1, em11_anim2, em11_anim3, em11_anim4};

static const EntityFunc em11_normalActions[] = {em11_init, em11_wait, em11_look, em11_tame, em11_jump, em11_land};
static const EntityFunc em11_actions[] = {em11_normal, em11_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em11_waitTimes[] = {0x3c, 0x5a, 0x78, 0x96};
static const u8 em11_hitbox[] = {0, 2, 6, 1, 4, 3, 5, 3};

// Per-frame update of em11: runs the handler for the enemy's condition (em11_actions).
void Em11(Entity *e) {
    EnemyFunctionHandler(e, em11_actions);
}

// Normal condition: runs the handler of the current action.
void em11_normal(Entity *e) {
    em11_normalActions[e->action](e);
}

// Damage handler of em11: only the shared knockback.
void em11_damage(Entity *e) {
    GenericKnockback(e, em11_actions);
}

// Sets up picture and hitbox and starts waiting.
void em11_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em11_hitbox;
    em11_waitSet(e);
}

// Waits for the random time, then looks around.
void em11_wait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->action = 2;
        InitAnimationForceUpdate(e, 1);
    }
}

// Waits for the looking animation to end, then crouches.
void em11_look(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        e->action = 3;
        InitAnimationForceUpdate(e, 2);
    }
}

// When the crouch is over, jumps towards a player (EmGetAimPl).
void em11_tame(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        e->action = 4;
        e->zVelocity = 0x16000;
        e->direction = GetFacingDirection(e, EmGetAimPl());
        InitAnimationForceUpdate(e, 3);
        EnqueueSFX(0x31);
    }
}

// Moves through the air until it lands.
void em11_jump(Entity *e) {
    if ((e->frame & 0x80) == 0) {
        UpdateAnimationSingleFrame(e);
    }
    ProcessMovement0(e);
    if (UpdateGravity(e, 0x1200) != 0) {
        return;
    }
    e->action = 5;
    InitAnimationForceUpdate(e, 4);
}

// Waits for the landing animation to end, then waits again.
void em11_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) != 0) {
        em11_waitSet(e);
    }
}

// Starts a wait with a random time from em11_waitTimes.
void em11_waitSet(Entity *e) {
    e->action = 1;
    e->timer = em11_waitTimes[Random() & 3];
    InitAnimationForceUpdate(e, 0);
}
