#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"

// Actors em05 and em0d.
//
// - em05: walks around; by type it can also hop, jump and press down on a player, or throw projectiles.
// - em0d: uses the em05 handlers, but when beaten it collapses and later gets up again (em0d_die).

// Actor field of em05 at 0x7c, past the shared Entity fields: the pose id kept while the boss is hit
typedef struct Vars_em05Damage {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 savedHitType;
} Vars_em05Damage;

void em05_init(Entity *e);
void em05_move1(Entity *e);
void em05_jump0(Entity *e);
void em05_land(Entity *e);
void em05_jump1(Entity *e);
void em05_press(Entity *e);
void em05_normal(Entity *e);
void em05_damage(Entity *e);
void em0d_die(Entity *e);
void em05_stop(Entity *e);
void em05_move0(Entity *e);
void em05_move2(Entity *e);
void em05_nage(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em05_anim0[] = {
    0, 7, 0, 0x40, 1, 7, 0, 0x40, 2, 7, 0, 0x40, 3, 7, 0, 0x40, 4, 7, 0, 0x40, 5, 7, 0, 0xc0,
    0x18, 0,
};
static const u8 em05_anim1[] = {
    0, 7, 1, 0x40, 1, 7, 1, 0x40, 2, 7, 1, 0x40, 3, 7, 1, 0x40, 4, 7, 1, 0x40, 5, 7, 1, 0xc0,
    0x18, 0,
};
static const u8 em05_anim2[] = {
    24, 6, 0, 0, 25, 6, 0, 0, 26, 6, 0, 0, 27, 6, 0, 0, 28, 6, 0, 0, 29, 6, 0, 0,
    30, 6, 0, 0, 31, 6, 0, 0, 32, 6, 0, 0, 33, 6, 0, 0, 34, 6, 0, 0, 34, 255, 0, 0x80,
    4, 0,
};
static const u8 em05_anim3[] = {
    33, 5, 0, 0, 32, 5, 0, 0, 31, 5, 0, 0, 30, 5, 0, 0, 29, 5, 0, 0, 28, 5, 0, 0,
    27, 5, 0, 0, 26, 5, 0, 0, 25, 5, 0, 0, 24, 5, 0, 0, 24, 255, 0, 0x80,
};
static const u8 em05_anim4[] = {19, 12, 0, 0, 20, 7, 0, 0, 21, 6, 0, 0, 21, 255, 0, 0x80, 4, 0};
static const u8 em05_anim5[] = {19, 12, 1, 0, 20, 7, 1, 0, 21, 6, 1, 0, 21, 255, 1, 0x80, 4, 0};
static const u8 em05_anim6[] = {22, 8, 0, 0, 18, 2, 0, 0, 18, 255, 0, 0x80};
static const u8 em05_anim7[] = {22, 8, 1, 0, 18, 2, 1, 0, 18, 255, 1, 0x80};
static const u8 em05_anim8[] = {23, 255, 0, 0x80};
static const u8 em05_anim9[] = {23, 255, 1, 0x80};
static const u8 em05_anim10[] = {22, 21, 0, 0, 22, 255, 0, 0x80};
static const u8 em05_anim11[] = {22, 21, 1, 0, 22, 255, 1, 0x80};
static const u8 em05_anim12[] = {
    6, 4, 0, 0, 7, 4, 0, 1, 8, 4, 0, 1, 9, 4, 0, 1, 10, 4, 0, 1, 11, 4, 0, 1,
    12, 4, 0, 1, 13, 4, 0, 2, 14, 4, 0, 0, 15, 4, 0, 0, 16, 4, 0, 0, 17, 4, 0, 0,
    17, 255, 0, 0x80,
};

static const EntityFunc em05_type2Actions[] = {em05_init, em05_move1, em05_jump0, em05_land, em05_jump1, em05_press};
static const s8 em0d_dieSway[] = {-1, 1, 1, -1};
static const EntityFunc em0d_noHazardActions[] = {
    em05_normal, em05_damage, KnockbackMove, em0d_die, em05_stop, EnemyVanish,
};
static const EntityFunc em05_type1Actions[] = {em05_init, em05_move0, em05_jump0, em05_land};
static const EntityFunc em05_type3Actions[] = {em05_init, em05_move2, em05_jump0, em05_land, em05_nage};
static const EntityFunc em05_type0Actions[] = {em05_init, em05_move0};
static const u8 em05_hitbox[] = {0, 1, 6, 4, 3, 5, 6, 5, 4};
extern const u8 *const em05_anims[] = {
    em05_anim0, em05_anim1, em05_anim2, em05_anim3, em05_anim4, em05_anim5, em05_anim6, em05_anim7, em05_anim8,
    em05_anim9, em05_anim10, em05_anim11, em05_anim12,
};

static const EntityFunc *const em05_typeActions[] = {
    em05_type0Actions, em05_type1Actions, em05_type2Actions, em05_type3Actions,
};
static const EntityFunc em05_actions[] = {em05_normal, em05_damage, KnockbackMove, EmDie, em05_stop, EnemyVanish};

// Per-frame update of em05: runs the handler for the enemy's condition (em05_actions).
void em05_main(Entity *e) {
    EnemyFunctionHandler(e, em05_actions);
}

// Normal condition: runs the handler of the current action from the table of this type.
void em05_normal(Entity *e) {
    em05_typeActions[e->type][e->action](e);
}

// Damage handler of em05. While stunned it ends a running jump and replaces hitType by 6 (the old value is saved). When
// subAction is 0xff it hops away from the hit (action 2), otherwise the shared knockback runs.
void em05_damage(Entity *e) {
    if (e->confusedTime != 0) {
        if (e->action == 2 || (e->type != 3 && e->action == 4)) {
            e->action++;
            e->timer = 0;
        }
        VARS(Vars_em05Damage, e)->savedHitType = e->hitType;
        e->hitType = 6;
    }
    if (e->subAction == 0xff) {
        e->action = 2;
        e->subAction = 0;
        e->zVelocity = 0x18000;
        e->speed = 0x100;
        e->direction = e->knockbackDirection;
        e->hitType = 6;
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
        EnqueueSFX(0x31);
        return;
    }
    GenericKnockback(e, em05_actions);
}

// Stun handler: runs the shared stun code and restores the saved hitType when the stun is over.
void em05_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->hitType = V(e)->savedHitType;
    }
}

// Sets up picture and hitbox, remembers the spawn health, gives type 3 a random delay before its first throw and picks
// a first direction.
void em05_init(Entity *e) {
    if (e->type != 0) {
        e->hitType = 9;
    }
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 6;
    V(e)->initHealth = e->health;
    e->hitbox = em05_hitbox;
    if (e->type == 3) {
        e->subtimer = (Random() & 0x7f) + 0x40;
    }
    e->action++;
    e->timer = 1;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
    em05DirChange(e);
}

// Walks, choosing a new random direction every 30 to 58 frames.
void em05_move0(Entity *e) {
    if (--e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Hops until it lands, then starts the landing animation.
void em05_jump0(Entity *e) {
    ProcessMovement2(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1100) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, e->animationState + 6);
}

// Waits for the landing animation to end, then walks again.
void em05_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->animationState = 0;
    e->speed = 0x80;
    e->statusFlags &= 0xef;
    e->hitType = 9;
    InitAnimationForceUpdate(e, 0);
}

// em05_move1 (0x02038f3c): em05 walks in one direction for a while, then turns to a target found by FindTargetInRange
void em05_move1(Entity *e) {
    Entity *target;
    u8 facing;

    target = 0;
    if (e->subtimer != 0) {
        e->subtimer--;
    } else {
        target = FindTargetInRange(e, 0x40, 0x30);
    }
    if (target != 0) {
        e->action = 4;
        e->direction = GetFacingDirection(e, target);
        e->zVelocity = 0x1c000;
        e->speed = 0x180;
        e->statusFlags = e->statusFlags | 0x10;
        e->hitType = 6;
        facing = EmCharDir2(e->direction);
        if (facing != 0xff) {
            e->animationState = facing;
        }
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
        EnqueueSFX(0x31);
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Jumps at the target; when the animation ends it hangs for 12 frames before pressing down.
void em05_jump1(Entity *e) {
    ProcessMovement2(e);
    UpdateGravity(e, 0x1400);
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->timer = 0xc;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

// Waits out the timer, drops fast, and on landing plays the landing animation with its sound.
void em05_press(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (UpdateGravity(e, 0x28000) != 0) {
        return;
    }
    e->action = 3;
    e->subtimer = 0x10;
    InitAnimationForceUpdate(e, e->animationState + 0xa);
    EnqueueSFX(0x5e);
}

// Walks like em05_move0; when subtimer runs out it stops and starts to throw.
void em05_move2(Entity *e) {
    if (e->subtimer != 0) {
        e->subtimer--;
        if (e->subtimer == 0) {
            e->action = 4;
            e->timer = 0x20;
            e->subtimer = 0;
            e->hitType = 6;
            InitAnimationForceUpdate(e, 0xc);
            return;
        }
    }
    if (--e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Throwing (nage). Animation frame 1 looks for a player in range (the range grows by 0x20 every 4 tries), frame 2
// throws a projectile at that player or in a random direction, and the end of the animation returns to walking.
void em05_nage(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        if (e->child != NULL) {
            return;
        }
        e->child = FindTargetInRange(e, e->timer, e->timer);
        e->subtimer++;
        if ((e->subtimer & 3) == 0) {
            e->timer += 0x20;
        }
        return;
    }
    if (e->frame == 2) {
        e->frame = 0;
        Entity *projectile = GetTamaWork(0);
        if (projectile != NULL) {
            projectile->direction = Random() & 0x1f;
            if (e->child != NULL) {
                projectile->direction = GetFacingDirection(e, e->child);
            } else {
                projectile->direction = Random() & 0x1f;
            }
            if (e->objId != 5) {
                projectile->type = 1;
            }
            ObjPosCopy(e, projectile);
            EnqueueSFX(0xc);
        }
        e->child = NULL;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->subtimer = (Random() & 0x7f) + 0x40;
    e->animationState = 0;
    e->hitType = 9;
    InitAnimationForceUpdate(e, 0);
}

// Picks a random direction and switches the animation when it faces another side.
void em05DirChange(Entity *e) {
    u8 direction = Random() & 0x1f;
    e->direction = direction;
    u8 newAnim = EmCharDir2(direction);
    if (newAnim == 0xff || newAnim == e->animationState) {
        return;
    }
    e->animationState = newAnim;
    InitAnimationForceUpdate(e, newAnim);
}

// Dead handler of em0d: falls down, lies for 480 frames (shaking in the last 60), then gets up with its spawn health.
void em0d_die(Entity *e) {
    switch (VB(e)->jumpPhase) {
    case 0:
        if (UpdateGravity(e, 0x20000) != 0) {
            return;
        }
        e->confusedTime = 0;
        VB(e)->jumpPhase++;
        VB(e)->jumpTimer = 0x1e0;
        e->statusFlags |= 0x80;
        e->hitType = 0x44;
        InitAnimationForceUpdate(e, 2);
        EnqueueSFX(0x16);
        break;
    case 1:
        UpdateAnimationSingleFrame(e);
        VB(e)->jumpTimer--;
        if (VB(e)->jumpTimer == 0) {
            VB(e)->jumpPhase++;
            InitAnimationForceUpdate(e, 3);
            break;
        }
        if (VB(e)->jumpTimer < 0x3c) {
            e->x.HALF.HI += em0d_dieSway[VB(e)->jumpTimer & 3];
        }
        break;
    case 2:
        UpdateAnimationSingleFrame(e);
        if ((e->frame & 0x80) == 0) {
            break;
        }
        VB(e)->jumpPhase = 0;
        e->action = 1;
        e->timer = 1;
        e->subtimer = 0x10;
        e->speed = 0x80;
        e->animationState = 0;
        e->hitType = 6;
        e->health = VB(e)->healthBackup;
        InitAnimationForceUpdate(e, 0);
        break;
    }
}

// Per-frame update of em0d: like em03 it uses EnemyCheckHazard and RunEnemyHazard, otherwise it runs the handler for the
// enemy's condition (em0d_noHazardActions).
void Em0d(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    int hazard = EnemyCheckHazard(e);
    if (hazard != 0) {
        RunEnemyHazard(e, hazard);
    } else {
        em0d_noHazardActions[GetNextFunction(e)](e);
    }
}
