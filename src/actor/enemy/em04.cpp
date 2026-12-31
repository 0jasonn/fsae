#include "engine/functions.h"
#include "actor/enemy/em03.h"
#include "global.h"
#include "actor/enemy/em04_move.h"

// Actor em04: walks around and dashes at a player in line with it.

void em04_normal(Entity *e);
void em04_damage(Entity *e);
void em04_init(Entity *e);
void em04_getdir(Entity *e);
void em04_dush(Entity *e);

static const EntityFunc em04_actions[] = {em04_normal, em04_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const EntityFunc em04_normalActions[] = {em04_init, em04_getdir, em04_move, em04_dush};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em04_anim0[] = {4, 10, 0, 0x40, 5, 8, 0, 0x40, 6, 11, 0, 0x40, 7, 12, 0, 0xc0, 0x10, 0};
static const u8 em04_anim1[] = {0, 10, 1, 0x40, 1, 8, 1, 0x40, 2, 11, 1, 0x40, 3, 12, 1, 0xc0, 0x10, 0};
static const u8 em04_anim2[] = {8, 10, 0, 0x40, 9, 8, 0, 0x40, 10, 11, 0, 0x40, 11, 12, 0, 0xc0, 0x10, 0};
static const u8 em04_anim3[] = {0, 10, 0, 0x40, 1, 8, 0, 0x40, 2, 11, 0, 0x40, 3, 12, 0, 0xc0, 0x10, 0};
static const u8 em04_anim4[] = {4, 6, 0, 0x40, 5, 3, 0, 0x40, 6, 7, 0, 0x40, 7, 8, 0, 0xc0, 0x10, 0};
static const u8 em04_anim5[] = {0, 6, 1, 0x40, 1, 3, 1, 0x40, 2, 7, 1, 0x40, 3, 8, 1, 0xc0, 0x10, 0};
static const u8 em04_anim6[] = {8, 6, 0, 0x40, 9, 3, 0, 0x40, 10, 7, 0, 0x40, 11, 8, 0, 0xc0, 0x10, 0};
static const u8 em04_anim7[] = {0, 6, 0, 0x40, 1, 3, 0, 0x40, 2, 7, 0, 0x40, 3, 8, 0, 0xc0, 0x10, 0};

static const u8 em04_hitbox[] = {0, 2, 6, 3, 3, 6, 4, 4};
extern const u8 *const em04_anims[] = {
    em04_anim0, em04_anim1, em04_anim2, em04_anim3, em04_anim4, em04_anim5, em04_anim6, em04_anim7,
};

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
