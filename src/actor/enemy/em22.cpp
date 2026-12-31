#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em22.h"
#include "actor/enemy/em22_2.h"
#include "actor/enemy/em21_buttobi.h"
#include "actor/enemy/em21_2.h"
#include "engine/player.h"

// Actor em22: watches for a player in range and follows them, faster and faster. Hits make it change through damage
// stages that wear off again.

void em22_init(Entity *e);
void em22_aim(Entity *e);
void em22_move(Entity *e);
void em22_normal(Entity *e);
void em22_damage(Entity *e);

static const u8 em22_hitbox[] = {0, 0, 6, 4, 4, 6, 6, 6};
static const EntityFunc em22_actionTable[] = {em22_init, em22_aim, em22_move}; // index = e->action
// State table of em22
static const EntityFunc em22_stateTable[] = {
    em22_normal, em22_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const u8 em22_moveTimerTable[] = {30, 30, 30, 60, 60, 60, 90, 90}; // move time picked by Random() & 7
// Aim time picked by Random() & 7
static const u8 em22_aimTimerTable[] = {0x78, 0x78, 0x78, 0xb4, 0xb4, 0xb4, 0xf0, 0xf0};
static const u8 em22_dmgAnimTable[] = {4, 1, 2}; // animation per damage stage

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em22_anim0[] = {0, 8, 0, 0, 1, 8, 0, 0, 2, 8, 0, 0, 3, 8, 0, 0x80, 0x10, 0};
static const u8 em22_anim1[] = {4, 7, 0, 0, 5, 7, 0, 0, 15, 7, 0, 0, 16, 7, 0, 0, 17, 7, 0, 0x80, 0x10, 0};
static const u8 em22_anim2[] = {6, 7, 0, 0, 7, 7, 0, 0, 18, 7, 0, 0, 19, 7, 0, 0, 20, 7, 0, 0x80, 0x10, 0};
static const u8 em22_anim3[] = {
    8, 7, 0, 0, 9, 7, 0, 0, 8, 7, 0, 0, 9, 30, 0, 0, 11, 7, 0, 0, 12, 7, 0, 0,
    13, 7, 0, 0, 14, 7, 0, 0x80, 0x10, 0,
};
static const u8 em22_anim4[] = {10, 7, 0, 0, 0, 7, 0, 0, 10, 7, 0, 0, 10, 255, 0, 0x80};

extern const u8 *const em22_anims[] = {em22_anim0, em22_anim1, em22_anim2, em22_anim3, em22_anim4};

// Per-frame update of em22: runs the handler for the enemy's condition.
void Em22(Entity *e) {
    EnemyFunctionHandler(e, em22_stateTable);
}

// Normal condition: runs the recovery timer and the handler of the current action, then goes back to the resting
// picture after animation 4.
void em22_normal(Entity *e) {
    dmgmgr(e);
    em22_actionTable[e->action](e);
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    if (e->animationState != 4) {
        return;
    }
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
}

// Damage handler: a hit (not of kind 0x94 or 0x95) slows it and raises the damage stage, up to 3. Then the shared
// knockback.
void em22_damage(Entity *e) {
    if ((u8)((e->contactFlags & 0x7f) - 4) <= 0x1e) {
        if (e->contactFlags != 0x95 && e->contactFlags != 0x94) {
            s32 stage;
            e->speed = 0x40;
            if (VARS(Vars_em22, e)->damageStage < 3) {
                stage = VARS(Vars_em22, e)->damageStage + 1;
                if ((u8)stage == 3) {
                    e->hitType = 0x35;
                }
                VARS(Vars_em22, e)->damageTimer = 0x1e;
                VARS(Vars_em22, e)->damageStage = stage;
                if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    VARS(Vars_em22, e)->damageTimer += 0x14;
                }
                e->animationState = VARS(Vars_em22, e)->damageStage;
                InitAnimationForceUpdate(e, VARS(Vars_em22, e)->damageStage);
                EnqueueSFX(0x5b);
            }
        }
    }
    GenericKnockback(e, em22_stateTable);
}

// Sets up picture, shadow and hitbox.
void em22_init(Entity *e) {
    e->action = 1;
    e->timer = 0x1e;
    e->groundFxOffsetY = 5;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 2;
    e->drawFlags.shadowMode = 1;
    e->hitbox = em22_hitbox;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
}

// After the pause, takes a player in range as target and starts to follow for a random time.
void em22_aim(Entity *e) {
    Entity *target;
    u8 timer;
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    target = FindTargetInRange(e, 0x60, 0x50);
    if (target == NULL) {
        return;
    }
    VARS(Vars_em22, e)->aimTarget = target;
    e->direction = GetFacingDirection(e, target);
    e->action = 2;
    timer = em22_aimTimerTable[Random() & 7];
    e->speed = 0x40;
    VARS(Vars_em22, e)->speedTimer = 8;
    e->timer = timer;
}

// Follows the target, turning every 8 frames, until the time is over; then pauses.
void em22_move(Entity *e) {
    if ((frameCounter.frame & 7) == 0) {
        TurnDirectionToward(e, GetDirectionToEntity(e, VARS(Vars_em22, e)->aimTarget));
    }
    spdmgr(e);
    ProcessMovement0(e);
    if (--e->timer == 0) {
        e->action = 1;
        e->timer = em22_moveTimerTable[Random() & 7];
    }
}

// Lowers the damage stage by one each time damageTimer runs out, and changes the picture to match.
void dmgmgr(Entity *e) {
    s32 anim;
    if (VARS(Vars_em22, e)->damageTimer == 0) {
        return;
    }
    if (--VARS(Vars_em22, e)->damageTimer != 0) {
        return;
    }
    if (--VARS(Vars_em22, e)->damageStage != 0) {
        VARS(Vars_em22, e)->damageTimer = 0x1e;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            VARS(Vars_em22, e)->damageTimer += 0x14;
        }
    }
    anim = em22_dmgAnimTable[VARS(Vars_em22, e)->damageStage];
    e->hitType = 0x34;
    e->animationState = anim;
    InitAnimationForceUpdate(e, anim);
}

// Adds 0x20 to the speed every 8 frames, up to 0x200.
void spdmgr(Entity *e) {
    if (VARS(Vars_em22, e)->speedTimer != 0) {
        VARS(Vars_em22, e)->speedTimer--;
        return;
    }
    VARS(Vars_em22, e)->speedTimer = 8;
    if (e->speed < 0x200) {
        e->speed += 0x20;
    }
}
