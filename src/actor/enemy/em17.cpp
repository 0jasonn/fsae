#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em17.h"
#include "actor/enemy/em17_fall.h"
#include "actor/enemy/em17_3.h"
#include "engine/player.h"

// Actor em17: Em17, em17_normal, em17_damage, em17_buttobi, em17_init, em17_move, em17_lift, em17_lift_init,
// em17_nop, em17_lift_throw, em17_lift_end, em17_batabata, em17_jump, em17_fall, em17_ball, em17_standup, buruburu.

// Entry of the actor: runs the state handler for the current action.
void Em17(Entity *e) {
    EnemyFunctionHandler(e, em17_stateTable);
}

// Runs the handler for the current action.
void em17_normal(Entity *e) {
    em17_actionTable[e->action](e);
}

// Knockback: a hit on a lifted object starts the lift-throw (action 4, hitType 0x26) and plays sound 0x238, a hit
// with hitType 0x26 gives invincibility and plays sound 0x60, a hit with hitType 7 plays sound 4.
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
// which moves carryFlag and carryTimer one byte up. The ROM uses 0x72 and 0x73, so this file declares them itself.
typedef struct Vars_em17_2 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // entity being carried / lifted (set in em17_move)
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ union {
        u8 liftFlag;    // set by em17_batabata, cleared by em17_lift_throw
        u16 shakeTimer; // countdown in buruburu, also set by em17_fall
    } field70;
    /* 72 */ u8 carryFlag;  // non-zero while the actor carries its target
    /* 73 */ u8 carryTimer; // frames until the carry is dropped
} Vars_em17_2;

#define V2(e) VARS(Vars_em17_2, e)

// Runs func_02084788, then while the actor is in pose 0x26 (lifted) its base direction goes through the wall check
// ReflectDirection as the direction and is stored back into the base direction.
void em17_buttobi(Entity *e) {
    func_02084788(e);
    if (e->hitType != 0x26) {
        return;
    }
    e->direction = e->knockbackDirection;
    ReflectDirection(e, e->wallFlags);
    e->knockbackDirection = e->direction;
}

// Init: sprite priority, the status flags, the hitbox, timer 1, action 1 and animation 0.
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

// Move: when FindTargetInRange returns an entity (not NULL), it becomes the new target and the old target becomes the
// child; carryFlag is set and carryTimer is 4. While carrying, the direction faces the target (averaged with the child
// when there is one) and the carry is dropped when carryTimer runs out. Without a carry it picks a random direction
// every 0x1e frames.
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
        V2(e)->carryFlag = 1;
        V2(e)->carryTimer = 4;
        if (child == V2(e)->target) {
            e->child = NULL;
        }
        V2(e)->target = child;
    } else if (V2(e)->carryTimer != 0) {
        V2(e)->carryTimer--;
        if (V2(e)->carryTimer == 0) {
            V2(e)->target = NULL;
            e->child = NULL;
            V2(e)->carryFlag = 0;
            e->timer = 1;
        }
    }
    if (V2(e)->carryFlag != 0) {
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
extern const u16 em17_wallMaskTable[];

// Batabata: a wall hit while the actor is in the air takes it to the lift pose, otherwise it falls with gravity (the
// fall stops at zero height, then the actor is walking again on the ground with its normal hitbox).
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

// The two arms are written out in full: the compiler merges their identical tails.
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

void em17_ball(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (buruburu(e) != 0) {
        RegisterCarryEntity(e);
    }
}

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
extern const s8 em17_shakeOffsetTable[];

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
