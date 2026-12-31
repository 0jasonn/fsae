#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"

// Actor em06: flies around with a height that follows its animation.

void em06_normal(Entity *e);
void em06_knockback(Entity *e);
void em06_init(Entity *e);
void em06_move(Entity *e);

static const EntityFunc em06_actions[] = {
    em06_normal, em06_knockback, KnockbackMoveFlying, EmDie, GenericConfused, EnemyVanish,
};
extern const u8 em06_hitbox[] = {0, 2, 5, 2, 3, 4, 4, 4};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 em06_anim0[] = {0, 3, 0, 0, 1, 3, 0, 1, 2, 3, 0, 2, 3, 3, 0, 3, 4, 3, 0, 4, 4, 255, 0, 0x80};
static const u8 em06_anim1[] = {5, 255, 0, 0x80};
extern const u8 *const em06_anims[] = {em06_anim0, em06_anim1};

static const EntityFunc em06_normalActions[] = {em06_init, em06_move};
static const s8 em06_heightByFrame[] = {1, -2, -5, -2, 1, 0, 0, 0};

// Per-frame update: runs the handler for the enemy's condition, then settles the collision layer and the draw order.
void Em06(Entity *e) {
    ApplyEnemyEventFlags(e);
    em06_actions[GetNextFunction(e)](e);
    ResolveCollisionLayer(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
}

// Normal condition: runs the handler of the current action.
void em06_normal(Entity *e) {
    em06_normalActions[e->action](e);
}

// Damage handler: only the shared knockback.
void em06_knockback(Entity *e) {
    GenericKnockback(e, em06_actions);
}

// Sets up picture and hitbox and picks a random direction.
void em06_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = em06_hitbox;
    e->action++;
    e->direction = Random() & 0x1f;
    InitAnimationForceUpdate(e, 0);
}

// Flies, bouncing off walls, with a new random direction each time the animation ends. The height comes from the
// animation frame.
void em06_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->direction = Random() & 0x1f;
        InitAnimationForceUpdate(e, 0);
    } else {
        ProcessMovement1Reflect(e);
    }
    e->z.HALF.HI = em06_heightByFrame[e->frame];
}
