#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1c.h"
#include "engine/player.h"
#include "types.h"

// Actor em1c: walks towards a player and attacks with a weapon object of its own (tama 6). It is pulled by magnets
// (EmMagneMove).

void em1c_normal(Entity *e);
void em1c_damage(Entity *e);
void em1c_init(Entity *e);
void em1c_wait(Entity *e);
void em1c_move(Entity *e);
void em1c_attackInit(Entity *e);
void em1c_attack(Entity *e);
void em1c_attackEnd(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1c_anim20[] = {12, 8, 0, 0};

static const u8 em1c_hitbox[] = {0, 6, 6, 4, 4, 6, 6, 6};
Em1cSharedState em1c_sharedState; // both words are cleared by em1c_init
// Indexed by e->action through EnemyFunctionHandler
static const EntityFunc em1c_actions[] = {em1c_normal, em1c_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
// Indexed by e->action
static const EntityFunc em1c_normalActions[] = {
    em1c_init, em1c_wait, em1c_move, em1c_attackInit, em1c_attack, em1c_attackEnd,
};
static const u8 em1c_searchRanges[] = {72, 64, 56, 48}; // lengths indexed by timer >> 4
static const u8 em1c_moveTimes[] = {0x40, 0x60, 0x80, 0xa0}; // timers indexed by Random() & 3
static const u8 em1c_charAnimTable[] = {0, 3, 2, 1}; // indexed by ((child->direction + 4) & 0x18) >> 3

static const u8 em1c_anim2[] = {17, 8, 0, 2};
static const u8 em1c_anim3[] = {18, 8, 0, 4};
static const u8 em1c_anim0[] = {19, 8, 0, 6};
static const u8 em1c_anim1[] = {16, 8, 0, 0};
static const u8 em1c_anim18[] = {21, 8, 0, 2};
static const u8 em1c_anim19[] = {22, 8, 0, 4};
static const u8 em1c_anim16[] = {23, 8, 0, 6};
static const u8 em1c_anim17[] = {20, 8, 0, 0};
static const u8 em1c_anim5[] = {9, 8, 0, 2};
static const u8 em1c_anim6[] = {10, 8, 0, 4};
static const u8 em1c_anim7[] = {11, 8, 0, 6};
static const u8 em1c_anim4[] = {8, 8, 0, 0};
static const u8 em1c_anim21[] = {13, 8, 0, 2};
static const u8 em1c_anim22[] = {14, 8, 0, 4};
static const u8 em1c_anim23[] = {15, 8, 0, 6};
static const u8 em1c_anim35[] = {27, 1, 1, 0, 28, 3, 1, 2, 29, 1, 1, 0x24, 27, 6, 1, 0, 27, 255, 1, 0x80, 4, 0};
static const u8 em1c_anim9[] = {2, 8, 0, 4};
static const u8 em1c_anim10[] = {3, 8, 0, 6};
static const u8 em1c_anim11[] = {0, 8, 0, 0};
static const u8 em1c_anim24[] = {5, 8, 0, 2};
static const u8 em1c_anim25[] = {6, 8, 0, 4};
static const u8 em1c_anim26[] = {7, 8, 0, 6};
static const u8 em1c_anim27[] = {4, 8, 0, 0};
static const u8 em1c_anim15[] = {9, 8, 1, 2};
static const u8 em1c_anim12[] = {8, 8, 1, 4};
static const u8 em1c_anim13[] = {11, 8, 1, 6};
static const u8 em1c_anim14[] = {10, 8, 1, 0};
static const u8 em1c_anim34[] = {24, 1, 0, 0, 25, 3, 0, 2, 26, 1, 0, 0x24, 24, 6, 0, 0, 24, 255, 0, 0x80, 4, 0};
static const u8 em1c_anim28[] = {12, 8, 1, 4};
static const u8 em1c_anim29[] = {15, 8, 1, 6};
static const u8 em1c_anim30[] = {14, 8, 1, 0};
static const u8 em1c_anim8[] = {1, 8, 0, 2};
static const u8 em1c_anim31[] = {13, 8, 1, 2};
static const u8 em1c_anim32[] = {30, 1, 0, 0, 31, 3, 0, 2, 32, 1, 0, 0x24, 30, 6, 0, 0, 30, 255, 0, 0x80, 4, 0};
static const u8 em1c_anim33[] = {27, 1, 0, 0, 28, 3, 0, 2, 29, 1, 0, 0x24, 27, 6, 0, 0, 27, 255, 0, 0x80, 4, 0};
extern const u8 *const em1c_anims[] = {
    em1c_anim0, em1c_anim1, em1c_anim2, em1c_anim3, em1c_anim4, em1c_anim5, em1c_anim6, em1c_anim7, em1c_anim8,
    em1c_anim9, em1c_anim10, em1c_anim11, em1c_anim12, em1c_anim13, em1c_anim14, em1c_anim15, em1c_anim16,
    em1c_anim17, em1c_anim18, em1c_anim19, em1c_anim20, em1c_anim21, em1c_anim22, em1c_anim23, em1c_anim24,
    em1c_anim25, em1c_anim26, em1c_anim27, em1c_anim28, em1c_anim29, em1c_anim30, em1c_anim31, em1c_anim32,
    em1c_anim33, em1c_anim34, em1c_anim35,
};

// Per-frame update: runs the handler for the enemy's condition.
void Em1c(Entity *e) {
    EnemyFunctionHandler(e, em1c_actions);
}

// Normal condition: the magnet pull (once set up), then the handler of the current action.
void em1c_normal(Entity *e) {
    if (e->action != 0) {
        EmMagneMove(e, 0x80);
    }
    em1c_normalActions[e->action](e);
}

// Damage handler: only the shared knockback.
void em1c_damage(Entity *e) {
    GenericKnockback(e, em1c_actions);
}

// Creates the weapon object and sets up picture and hitbox.
void em1c_init(Entity *e) {
    Vars_Em1c *vars = VARS(Vars_Em1c, e);
    Entity *tama;

    tama = EmGetTama(e, 6, 0);
    if (tama == NULL) {
        return;
    }
    tama->parent = e;
    e->child = tama;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->statusFlags |= 0x80;
    e->hitbox = em1c_hitbox;
    em1c_waitSet(e);
    e->animationState = 0xff;
    e->direction = Random() & 0x18;
    vars->grabbed = NULL;
    em1c_sharedState.timer = 0;
    em1c_sharedState.lastControlledPlayer = 0;
}

// Stands until timer runs out, then walks towards the player it has noticed, or in a random direction. In single player
// mode it goes for the controlled player, with a delay of 90 frames after the player switched.
void em1c_wait(Entity *e) {
    void *app;

    charMove(e, 0);
    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) == 0) {
        if (em1c_sharedState.lastControlledPlayer != *Knife_Single_SinglePlay_GetInstance()) {
            em1c_sharedState.lastControlledPlayer = *Knife_Single_SinglePlay_GetInstance();
            em1c_sharedState.timer = 0x5a;
        }
    }
    if (em1c_sharedState.timer != 0) {
        em1c_sharedState.timer -= 1;
    }
    e->timer -= 1;
    if (e->timer == 0) {
        e->action = 2;
        e->timer = em1c_moveTimes[Random() & 3];
        if (VARS(Vars_Em1c, e)->grabbed != NULL) {
            e->direction = (GetDirectionToEntity(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
            return;
        }
        e->direction = Random() & 0x18;
        return;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        u8 size = em1c_searchRanges[e->timer >> 4];
        VARS(Vars_Em1c, e)->grabbed = FindTargetInRange(e, size, size);
        if (VARS(Vars_Em1c, e)->grabbed == NULL || em1c_sharedState.timer == 0) {
            VARS(Vars_Em1c, e)->grabbed = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        if (VARS(Vars_Em1c, e)->grabbed != NULL) {
            e->direction = (GetFacingDirection(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
        }
    }
    if (VARS(Vars_Em1c, e)->grabbed != NULL) {
        return;
    }
    {
        u8 size = em1c_searchRanges[e->timer >> 4];
        Entity *found = FindTargetInRange(e, size, size);
        VARS(Vars_Em1c, e)->grabbed = found;
        if (found == NULL) {
            return;
        }
        e->direction = (GetFacingDirection(e, found) + 4) & 0x18;
    }
}

// Walks until timer runs out or the way is blocked. When a player is in line and cooldown is over, it starts an attack.
void em1c_move(Entity *e) {
    void *app;
    u32 input;

    app = KnifeApp_getInstance();
    if (KnifeApp_isWirelessMode(app) == 0) {
        if (em1c_sharedState.lastControlledPlayer != *Knife_Single_SinglePlay_GetInstance()) {
            em1c_sharedState.lastControlledPlayer = *Knife_Single_SinglePlay_GetInstance();
            em1c_sharedState.timer = 0x5a;
        }
    }
    if (em1c_sharedState.timer != 0) {
        em1c_sharedState.timer -= 1;
    }
    charMove(e, 0x10);
    if (VARS(Vars_Em1c, e)->cooldown != 0) {
        VARS(Vars_Em1c, e)->cooldown -= 1;
    }
    if (ProcessMovement0(e) == 0) {
        e->timer = 1;
    }
    e->timer -= 1;
    if (VARS(Vars_Em1c, e)->cooldown == 0) {
        input = CheckPlayerInLine(e, 0x10);
        if ((input & 0x80) != 0) {
            if (KnifeApp_isWirelessMode(app) == 0) {
                if (em1c_sharedState.timer != 0) {
                    return;
                }
                e->action = 3;
                e->timer = 0x10;
                e->subtimer = 1;
                e->direction = (GetFacingDirection(e, VARS(Vars_Em1c, e)->grabbed) + 4) & 0x18;
                return;
            }
            e->action = 3;
            e->timer = 0x10;
            e->subtimer = 1;
            e->direction = input & 0x18;
            return;
        }
    }
    if (e->timer == 0) {
        em1c_waitSet(e);
    }
}

// Stands until the weapon object sets bit 1 of subtimer, then starts the attack animation.
void em1c_attackInit(Entity *e) {
    charMove(e, 0);
    if ((e->subtimer & 0x2) == 0) {
        return;
    }
    e->action = 4;
    InitAnimationForceUpdate(e, (u8)(e->animationState + 0x20));
}

// Plays the attack animation while bit 1 of subtimer is set, pausing at frame flag 0x20; bit 7 of subtimer ends the
// attack.
void em1c_attack(Entity *e) {
    if (e->subtimer & 0x2) {
        UpdateAnimationSingleFrame(e);
        if (e->frame & 0x20) {
            e->subtimer &= 0xfd;
            e->frame &= 0xf;
        }
    }
    if (e->subtimer & 0x80) {
        e->action = 5;
        e->animationState = 0xff;
        charMove(e, 0);
    }
}

// Waits until subtimer is 0 again, then goes back to waiting, with 120 frames before the next attack.
void em1c_attackEnd(Entity *e) {
    charMove(e, 0);
    if (e->subtimer == 0) {
        em1c_waitSet(e);
        VARS(Vars_Em1c, e)->cooldown = 0x78;
    }
}

// charMove (0x0202fa80): when the quadrant the child faces (looked up from the child's direction) or the facing direction
// of the enemy changed, caches both and restarts the animation for the new pair.
void charMove(Entity *e, u8 mode) {
    int quadrant = em1c_charAnimTable[((e->child->direction + 4) & 0x18) >> 3];
    if (quadrant == VARS(Vars_Em1c, e)->cachedQuadrant && (e->direction >> 3) == e->animationState) {
        return;
    }
    VARS(Vars_Em1c, e)->cachedQuadrant = quadrant;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, mode + (e->animationState << 2) + VARS(Vars_Em1c, e)->cachedQuadrant);
}

// Wait state setter.
void em1c_waitSet(Entity *e) {
    e->action = 1;
    e->timer = 0x3c;
    e->subtimer = 0;
}
