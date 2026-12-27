#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1e.h"

// Actors em1e and em1f.
//
// - em1e: walks, charges at a player in line, and can be turned over and dazed.
// - em1f: slides when a player is in line or it is hit, faster and faster until it is blocked.

extern const EntityFunc em1e_actions[];
extern const EntityFunc em1e_normalActions[];
extern const u8 em1e_hitbox[];
extern const u8 em1e_moveTimers[];
extern const s8 em1e_piyoriSway[];
extern const EntityFunc em1f_actions[];
extern const u8 em1f_hitbox[];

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

// Per-frame update of em1f: runs the handler of the current action.
void Em1f(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em1f_actions[e->action](e);
}

// Sets up picture and hitbox.
void em1f_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em1f_hitbox;
    InitAnimationForceUpdate(e, 0);
}

// Starts to slide towards a player in line, or away (the opposite of its last direction) on a contact of kind 1 to 3.
void em1f_wait(Entity *e) {
    u32 result = CheckPlayerInLine(e, 0xa);
    if (result & 0x80) {
        e->action = 2;
        e->speed = 0x40;
        e->direction = result & 0x18;
        InitAnimationForceUpdate(e, 1);
        return;
    }
    if (e->contactFlags < 1 || e->contactFlags > 3) {
        return;
    }
    e->action = 2;
    e->speed = 0x40;
    e->direction ^= 0x10;
    InitAnimationForceUpdate(e, 1);
}

// Slides, gaining speed, until it is blocked.
void em1f_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (ProcessMovement0(e) != 0) {
        if (e->speed < 0x110) {
            e->speed += 8;
        }
        return;
    }
    e->action = 3;
    InitAnimationForceUpdate(e, 2);
}

// Waits for the stopping animation to end, then waits again.
void em1f_stop(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 1;
    }
}
