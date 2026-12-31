#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "engine/data_0212c540.h"

// Actor em1e: walks, charges at a player in line, and can be turned over and dazed.

void em1e_normal(Entity *e);
void em1e_damage(Entity *e);
void em1e_init(Entity *e);
void em1e_move(Entity *e);
void em1e_dushinit(Entity *e);
void em1e_dush(Entity *e);
void em1e_dushend(Entity *e);
void em1e_return(Entity *e);
void em1e_hikkurikaeri(Entity *e);
void em1e_piyori(Entity *e);

static const EntityFunc em1e_actions[] = {em1e_normal, em1e_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const EntityFunc em1e_normalActions[] = {
    em1e_init, em1e_move, em1e_dushinit, em1e_dush, em1e_dushend, em1e_return, em1e_hikkurikaeri, em1e_piyori,
};
static const u8 em1e_moveTimers[] = {48, 72, 96, 120};
static const s8 em1e_piyoriSway[] = {1, -1, -1, 1};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1e_anim0[] = {4, 12, 0, 0, 5, 12, 0, 0, 6, 12, 0, 0, 7, 12, 0, 0x80, 0x10, 0};
static const u8 em1e_anim1[] = {8, 12, 1, 0, 9, 12, 1, 0, 10, 12, 1, 0, 11, 12, 1, 0x80, 0x10, 0};
static const u8 em1e_anim2[] = {0, 12, 0, 0, 1, 12, 0, 0, 2, 12, 0, 0, 3, 12, 0, 0x80, 0x10, 0};
static const u8 em1e_anim3[] = {8, 12, 0, 0, 9, 12, 0, 0, 10, 12, 0, 0, 11, 12, 0, 0x80, 0x10, 0};
static const u8 em1e_anim4[] = {4, 12, 0, 0, 13, 255, 0, 0x80};
static const u8 em1e_anim5[] = {8, 12, 1, 0, 14, 255, 1, 0x80};
static const u8 em1e_anim6[] = {0, 12, 0, 0, 12, 255, 0, 0x80};
static const u8 em1e_anim7[] = {8, 12, 0, 0, 14, 255, 0, 0x80};
static const u8 em1e_anim8[] = {12, 4, 0, 0, 15, 4, 0, 0, 16, 4, 0, 0, 17, 4, 0, 0x80, 0x10, 0};
static const u8 em1e_anim9[] = {18, 255, 0, 0x80};
extern const u8 *const em1e_anims[] = {
    em1e_anim0, em1e_anim1, em1e_anim2, em1e_anim3, em1e_anim4, em1e_anim5, em1e_anim6, em1e_anim7, em1e_anim8,
    em1e_anim9,
};

static const u8 em1e_hitbox[] = {0, 0, 6, 4, 4, 6, 5, 5};

// Per-frame update: runs the handler for the enemy's condition (em1e_actions).
void em1e_main(Entity *e) {
    EnemyFunctionHandler(e, em1e_actions);
}

// Normal condition: runs the handler of the current action.
void em1e_normal(Entity *e) {
    em1e_normalActions[e->action](e);
}

// Damage handler. Some kinds of hit turn it over (action 6); a contact of kind 0 ends a running charge. Then the shared
// knockback.
void em1e_damage(Entity *e) {
    switch (e->contactFlags & 0x7f) {
        case 0:
            if (e->action == 3) {
                e->timer = 1;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 0x16:
        case 0x18:
        case 0x19:
        case 0x1a:
            if (e->action < 6) {
                e->action = 6;
                e->zVelocity = 0x18000;
                e->speed = 0xc0;
                e->direction = e->knockbackDirection;
                e->knockbackDuration = 0;
                e->hitType = 0x2f;
                InitAnimationForceUpdate(e, 9);
            }
            break;
    }
    GenericKnockback(e, em1e_actions);
}

// Sets up picture and hitbox and picks one of the four main directions.
void em1e_init(Entity *e) {
    e->action = 1;
    e->timer = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em1e_hitbox;
    e->direction = Random() & 0x18;
    InitAnimationForceUpdate(e, e->animationState = e->direction >> 3);
}

// Walks, changing direction now and then (rarely towards a player). A player in line makes it prepare a charge.
void em1e_move(Entity *e) {
    if (CheckPlayerInLine(e, 0xc) & 0x80) {
        e->action = 2;
        e->timer = 0x1e;
        e->child = GetFramePlayerEntity();
        e->direction = GetFacingDirection(e, e->child);
        InitAnimationForceUpdate(e, 8);
    } else {
        if (--e->timer == 0) {
            e->timer = em1e_moveTimers[Random() & 3];
            if (Random() & 0x1f) {
                e->direction = Random() & 0x18;
            } else {
                e->direction = (GetFacingDirection(e, EmGetAimPl()) + 4) & 0x18;
            }
            if ((e->direction >> 3) != e->animationState) {
                InitAnimationForceUpdate(e, e->animationState = e->direction >> 3);
            }
        }
        if (ProcessMovement0(e) == 0) {
            e->timer = 1;
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Waits 30 frames, then charges for 120 frames at speed 0x1c0.
void em1e_dushinit(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 3;
    e->timer = 0x78;
    e->speed = 0x1c0;
    InitAnimationForceUpdate(e, 8);
}

// Charges, turning towards the player every 8 frames; ends early when blocked.
void em1e_dush(Entity *e) {
    if (ProcessMovement2(e) == 0) {
        e->timer = 1;
    }
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        if ((e->timer & 7) == 0) {
            TurnDirectionToward(e, GetFacingDirection(e, e->child));
        }
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    InitAnimationForceUpdate(e, e->animationState + 4);
}

// Pause of 16 frames after the charge, then walks again.
void em1e_dushend(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->speed = 0x80;
    InitAnimationForceUpdate(e, e->animationState);
}

// Waits to land after getting up again, then walks.
void em1e_return(Entity *e) {
    if (UpdateGravity(e, 0x1800) == 0) {
        e->action = 1;
        e->timer = 1;
    }
}

// Turning over (hikkurikaeri): flies and bounces; once at rest it is dazed for 150 frames.
void em1e_hikkurikaeri(Entity *e) {
    ProcessMovement2(e);
    switch (GravityUpdate(e, 0x1800)) {
        case 0:
            e->action = 7;
            e->timer = 0x96;
        case 1:
            EnqueueSFX(0x31);
            break;
    }
}

// Dazed (piyori), shaking during the last 60 frames, then hops back onto its feet.
void em1e_piyori(Entity *e) {
    if (--e->timer != 0) {
        if (e->timer >= 0x3c) {
            return;
        }
        if ((e->timer & 1) == 0) {
            return;
        }
        e->x.HALF.HI += em1e_piyoriSway[(e->timer >> 1) & 3];
        return;
    }
    e->action = 5;
    e->zVelocity = 0x10000;
    e->speed = 0x80;
    e->hitType = 0x2e;
    InitAnimationForceUpdate(e, e->animationState);
    EnqueueSFX(0x31);
}
