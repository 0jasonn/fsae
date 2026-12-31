#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em17.h"
#include "actor/enemy/em17_fall.h"
#include "actor/enemy/em17_3.h"
#include "engine/player.h"

// Actor em17: runs away from players; when hit it hops and becomes a ball that can be picked up and thrown.

void em17_lift_init(Entity *e);
void em17_nop(Entity *e);
void em17_lift_throw(Entity *e);
void em17_lift_end(Entity *e);
void em17_init(Entity *e);
void em17_move(Entity *e);
void em17_lift(Entity *e);
void em17_batabata(Entity *e);
void em17_jump(Entity *e);
void em17_ball(Entity *e);
void em17_standup(Entity *e);
void em17_normal(Entity *e);
void em17_damage(Entity *e);
void em17_buttobi(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em17_anim0[] = {
    0, 8, 0, 0x40, 1, 8, 0, 0x40, 2, 8, 0, 0x40, 3, 8, 0, 0x40, 4, 8, 0, 0x40, 5, 8, 0, 0xc0,
    0x18, 0,
};
static const u8 em17_anim1[] = {6, 255, 0, 0x80};
static const u8 em17_anim2[] = {9, 4, 0, 0, 9, 255, 0, 0x80};
static const u8 em17_anim3[] = {10, 255, 0, 0x80};
static const u8 em17_anim4[] = {9, 255, 0, 0x80};
static const u8 em17_anim5[] = {
    11, 6, 0, 0, 10, 6, 0, 0, 9, 6, 0, 0, 10, 6, 0, 0, 11, 6, 0, 0, 10, 6, 0, 0,
    9, 6, 0, 0, 10, 6, 0, 0, 11, 6, 0, 0, 10, 6, 0, 0, 10, 255, 0, 0x80, 4, 0,
};
static const u8 em17_anim6[] = {17, 255, 0, 0x80};
static const u8 em17_anim7[] = {16, 4, 0, 0, 0, 255, 0, 0x80};
static const u8 em17_anim8[] = {
    12, 4, 0, 0, 13, 4, 0, 0, 14, 4, 0, 0, 15, 4, 0, 0, 12, 4, 0, 0, 13, 4, 0, 0,
    14, 4, 0, 0, 15, 4, 0, 0, 12, 4, 0, 0, 13, 4, 0, 0, 14, 4, 0, 0, 15, 4, 0, 0,
    12, 4, 0, 0, 13, 4, 0, 0, 14, 4, 0, 0, 15, 4, 0, 0, 12, 4, 0, 0, 13, 4, 0, 0,
    14, 4, 0, 0, 15, 4, 0, 0, 12, 4, 0, 0, 13, 4, 0, 0, 14, 4, 0, 0, 15, 4, 0, 0,
    12, 4, 0, 0, 13, 4, 0, 0, 14, 4, 0, 0, 15, 4, 0, 0, 12, 4, 0, 0, 13, 4, 0, 0,
    14, 4, 0, 0, 15, 4, 0, 0x80, 0x80, 0,
};

static const u8 em17_hitbox[] = {0, 2, 6, 4, 4, 6, 5, 6, 8};
static const s8 em17_shakeOffsetTable[] = {-1, 1, 1, -1};
// Indexed by e->subAction
static const EntityFunc em17_liftTable[] = {em17_lift_init, em17_nop, em17_lift_throw, em17_lift_end, PutObjWork};
static const u16 em17_wallMaskTable[] = {0xe, 0xe000, 0xe0, 0xe00};
static const u8 em17_throwHitbox[] = {0, 0, 4, 3, 3, 4, 4, 4, 10};
// Indexed by e->action
static const EntityFunc em17_actionTable[] = {
    em17_init, em17_move, em17_lift, em17_batabata, em17_jump, em17_fall, em17_ball, em17_standup,
};
// Used by em17_damage and em17_lift_end
static const u8 em17_hitboxLift[] = {0, 0, 4, 3, 3, 4, 4, 4, 8};
// Passed to EnemyFunctionHandler
static const EntityFunc em17_stateTable[] = {
    em17_normal, em17_damage, em17_buttobi, EmDie, GenericConfused, EnemyVanish,
};

extern const u8 *const em17_anims[] = {
    em17_anim0, em17_anim1, em17_anim2, em17_anim3, em17_anim4, em17_anim5, em17_anim6, em17_anim7, em17_anim8,
};

// Entry of the actor: runs the state handler for the current action.
void Em17(Entity *e) {
    EnemyFunctionHandler(e, em17_stateTable);
}

// Runs the handler for the current action.
void em17_normal(Entity *e) {
    em17_actionTable[e->action](e);
}

// Damage handler. A weapon hit (contact kind 0x84 or more) on the walking enemy (hitType 0x25) makes it hop (action 4)
// into the ball form (hitType 0x26); a ball is pushed by further hits, except kind 0x80. Then the shared knockback.
void em17_damage(Entity *e) {
    if (e->contactFlags != 0x93) {
        if (e->hitType == 0x25 && e->contactFlags >= 0x84) {
            e->action = 4;
            e->zVelocity = 0x10000;
            e->hitType = 0x26;
            e->attackKnockback = 4;
            e->hitbox = em17_hitboxLift;
            e->animationState = 1;
            InitAnimationForceUpdate(e, 1);
            EnqueueSFX(0x238);
        } else if (e->hitType == 0x26 && e->contactFlags != 0x80) {
            e->iframes = 0xfa;
            e->knockbackDuration = 0x20;
            EnqueueSFX(0x60);
        } else if (e->hitType == 7 && e->contactFlags >= 0x84) {
            EnqueueSFX(4);
        }
    }
    GenericKnockback(e, em17_stateTable);
}

// File-local overlay. The shared Vars_em17 (enemy/em17.h) has a stray unk_71 byte after the 2-byte field70 union,
// which moves fleeFlag and fleeTimer one byte up. The ROM uses 0x72 and 0x73, so this file declares them itself.
typedef struct Vars_em17_2 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // player it runs away from (set in em17_move)
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ union {
        u8 liftFlag;    // set by em17_batabata, cleared by em17_lift_throw
        u16 shakeTimer; // countdown in buruburu, also set by em17_fall
    } field70;
    /* 72 */ u8 fleeFlag;  // non-zero while the actor runs away
    /* 73 */ u8 fleeTimer; // frames it keeps running after the last player seen
} Vars_em17_2;

#define V2(e) VARS(Vars_em17_2, e)

// Knockback: in the ball form (hitType 0x26) the knockback direction bounces off walls.
void em17_buttobi(Entity *e) {
    KnockbackMove(e);
    if (e->hitType != 0x26) {
        return;
    }
    e->direction = e->knockbackDirection;
    ReflectDirection(e, e->wallFlags);
    e->knockbackDirection = e->direction;
}

// Sets up picture and hitbox and starts walking.
void em17_init(Entity *e) {
    e->action = 1;
    e->timer = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em17_hitbox;
    e->carryFlags = 0;
    e->statusFlags |= 0x10;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
}

// Walking: while a player is in range it runs away, from the last two players seen (fleeFlag, which lasts
// 4 frames after the last sighting). Otherwise it takes a new diagonal direction every 30 frames.
void em17_move(Entity *e) {
    Entity *child;

    if (UpdateGravity(e, 0x1800)) {
        return;
    }
    child = FindTargetInRange(e, 0x38, 0x38);
    if (child != NULL) {
        if (V2(e)->target != NULL) {
            e->child = V2(e)->target;
        }
        V2(e)->fleeFlag = 1;
        V2(e)->fleeTimer = 4;
        if (child == V2(e)->target) {
            e->child = NULL;
        }
        V2(e)->target = child;
    } else if (V2(e)->fleeTimer != 0) {
        V2(e)->fleeTimer--;
        if (V2(e)->fleeTimer == 0) {
            V2(e)->target = NULL;
            e->child = NULL;
            V2(e)->fleeFlag = 0;
            e->timer = 1;
        }
    }
    if (V2(e)->fleeFlag != 0) {
        e->direction = (GetFacingDirection(V2(e)->target, e) + 4) & 0x1f;
        if (e->child != NULL) {
            e->direction = ((e->direction + GetFacingDirection(e->child, e) - 4) / 2) & 0x1f;
        }
    } else {
        e->timer--;
        if (e->timer == 0) {
            e->timer = 0x1e;
            e->direction = (Random() & 0x18) + 4;
        }
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Lift: runs the lift handler of the current sub action, then buruburu while the sub action is below 2.
void em17_lift(Entity *e) {
    em17_liftTable[e->subAction](e);
    if (e->subAction < 2) {
        buruburu(e);
    }
}

// Lift init: sub action 1, timer 4, clears the top status bit, animation 6.
void em17_lift_init(Entity *e) {
    e->subAction = 1;
    e->timer = 4;
    e->statusFlags &= 0x7f;
    e->animationState = 6;
    InitAnimationForceUpdate(e, 6);
    e->groundFxOffsetY = 0;
}

// Empty handler (the table entry for an action that does nothing).
void em17_nop(Entity *e) {
}

// Throw of the lifted object: after the timer, it flies with speed 0x180 and its throw hitbox.
void em17_lift_throw(Entity *e) {
    e->groundFxOffsetY = 5;
    if (e->direction == 0xff) {
        return;
    }
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->carryFlags = 0;
    e->action = 3;
    e->speed = 0x180;
    e->zVelocity = 0;
    e->statusFlags |= 0x80;
    e->hitType = 7;
    e->attackKnockback = 0xc;
    e->iframes = 0xf8;
    e->hitbox = em17_throwHitbox;
    V2(e)->field70.liftFlag = 0;
    e->animationState = 8;
    InitAnimationForceUpdate(e, 8);
}

// End of a lift: action 6, animation 5 and the lift hitbox.
void em17_lift_end(Entity *e) {
    e->action = 6;
    e->carryFlags = 0;
    e->statusFlags |= 0x80;
    e->hitbox = em17_hitboxLift;
    e->animationState = 5;
    InitAnimationForceUpdate(e, 5);
    e->groundFxOffsetY = 5;
}

// Wall mask per direction group (direction >> 3), tested against the wall flags.

// Flight after a throw (batabata, flapping): sinks slowly. On hitting a wall it becomes a ball and falls with gravity;
// on the ground it walks again with its normal hitbox.
void em17_batabata(Entity *e) {
    ProcessMovement2(e);
    UpdateAnimationSingleFrame(e);
    if (e->wallFlags & em17_wallMaskTable[e->direction >> 3]) {
        V(e)->field70.liftFlag = 1;
        e->hitType = 0x26;
        e->attackKnockback = 4;
        e->animationState = 5;
        InitAnimationForceUpdate(e, 5);
    }
    if (V(e)->field70.liftFlag == 0) {
        e->z.WORD += 0x4000;
    } else {
        UpdateGravity(e, 0x1800);
    }
    if (e->z.HALF.HI != 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->speed = 0x100;
    e->hitType = 0x25;
    e->attackKnockback = 0xc;
    e->hitbox = em17_hitbox;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
}

// Jump: starts the jump animation with a height of -4 when it is not playing, applies gravity, and switches to the
// landing animation when the vertical speed turns negative.
void em17_jump(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->animationState != 2) {
        e->z.HALF.HI = -4;
        e->animationState = 2;
        InitAnimationForceUpdate(e, 2);
    }
    UpdateGravity(e, 0x1800);
    if (e->zVelocity < 0) {
        e->action = 5;
        e->animationState = 3;
        InitAnimationForceUpdate(e, 3);
    }
}

// Falls and bounces; once at rest it is a ball for 600 frames. The two arms of the switch are written out in full: the
// compiler merges their identical tails.
void em17_fall(Entity *e) {
    switch (GravityUpdate(e, 0x1800)) {
    case 0:
        e->action = 6;
        VARS(Vars_Em17Fall, e)->shakeTimer = 0x258;
        e->animationState = 5;
        InitAnimationForceUpdate(e, 5);
        EnqueueSFX(0x31);
        break;
    case 1:
        e->animationState = 4;
        InitAnimationForceUpdate(e, 4);
        EnqueueSFX(0x31);
        break;
    }
    if (e->animationState != 4) {
        return;
    }
    if (e->zVelocity >= 0) {
        return;
    }
    e->animationState = 3;
    InitAnimationForceUpdate(e, 3);
}

// Ball on the ground: shakes (buruburu) and can be picked up.
void em17_ball(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (buruburu(e) != 0) {
        RegisterCarryEntity(e);
    }
}

// Waits for the standing up animation to end, then walks again.
void em17_standup(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 1;
        e->timer = 1;
        e->animationState = 0;
        InitAnimationForceUpdate(e, 0);
    }
}

// Horizontal offset added to the actor while it shakes, indexed by (shake timer & 6) >> 1.

// Shaking step: counts the shake timer down. When it runs out the actor stops (action 7, unless the player of its type
// is still in the lift state) and returns 0. While it shakes, the timer at 0x3c sets the flag 2 and odd timer values
// below 0x3c move the actor sideways. Returns 1 while the actor is still shaking.
int buruburu(Entity *e) {
    V(e)->field70.shakeTimer--;
    if (V(e)->field70.shakeTimer == 0) {
        if (e->action == 2 && playerWork[e->type2].jumpStatus != 0) {
            V(e)->field70.shakeTimer = 4;
        } else {
            e->action = 7;
            e->carryFlags = 0;
            e->statusFlags |= 0x80;
            e->hitType = 0x25;
            e->attackKnockback = 0xc;
            e->hitbox = em17_hitboxLift;
            e->animationState = 7;
            InitAnimationForceUpdate(e, 7);
            e->groundFxOffsetY = 5;
            return 0;
        }
    } else {
        if (V(e)->field70.shakeTimer == 0x3c) {
            e->carryFlags = 2;
        }
        if ((V(e)->field70.shakeTimer < 0x3c) & (V(e)->field70.shakeTimer & 1)) {
            e->x.HALF.HI += em17_shakeOffsetTable[(V(e)->field70.shakeTimer & 6) >> 1];
        }
    }
    return 1;
}
