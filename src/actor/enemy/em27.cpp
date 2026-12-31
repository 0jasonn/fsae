#include "engine/functions.h"
#include "actor/enemy/em26.h"
#include "global.h"

// Actor em27, a half of a split em26: it bounces about for a while. When both halves are gone a new em26 comes.

static const u8 em27_hitbox[] = {0, 0, 4, 2, 2, 4, 4, 4};
static const EntityFunc em27_mainTable[] = {
    em27_normal, em27_damage, KnockbackMove, em27_die, GenericConfused, EnemyVanish,
};
static const EntityFunc em27_normalTable[] = {em27_init, em27_move};

// Per-frame update: runs the handler for the enemy's condition.
void Em27(Entity *e) {
    ApplyEnemyEventFlags(e);
    em27_mainTable[GetNextFunction(e)](e);
}

// Normal condition: runs the handler of the current action.
void em27_normal(Entity *e) {
    em27_normalTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em27_damage(Entity *e) {
    GenericKnockback(e, em27_mainTable);
}

// Settles the respawn (cbubbleReset) and dies.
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

// Bounces about for 300 frames, blinking during the last 45, then disappears.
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

// Unpairs the other half (parent) if there is one; the last half schedules the new em26.
void cbubbleReset(Entity *e) {
    if (e->parent != NULL) {
        e->parent->parent = NULL;
        return;
    }
    BubbleReset(e);
}
