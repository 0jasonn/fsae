#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em16.h"

// Actor em16: looks around and walks; with a player in line ahead it goes on alert, then dashes or throws a projectile.

void em16_getdir(Entity *e);
void em16_normal(Entity *e);
void em16_damage(Entity *e);
void em16_init(Entity *e);
void em16_kyoro(Entity *e);
void em16_wait(Entity *e);
void em16_move(Entity *e);
void em16_kiran(Entity *e);
void em16_nage(Entity *e);
void em16_watch(Entity *e);
void em16_dush(Entity *e);

// Passed to EnemyFunctionHandler / GenericKnockback
static const EntityFunc em16_stateTable[] = {
    em16_normal, em16_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
static const u8 em16_hitbox[] = {0, 2, 6, 3, 4, 5, 6, 6};
// Indexed by e->action
static const EntityFunc em16_actionTable[] = {
    em16_init, em16_kyoro, em16_wait, em16_getdir, em16_move, em16_kiran, em16_nage, em16_watch, em16_dush,
};
static const u8 em16_animTable[] = {16, 19, 22, 25}; // animation per animationState (0..3)

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em16_anim0[] = {2, 255, 0, 0x80};
static const u8 em16_anim1[] = {1, 255, 1, 0x80};
static const u8 em16_anim2[] = {0, 255, 0, 0x80};
static const u8 em16_anim3[] = {1, 255, 0, 0x80};
static const u8 em16_anim4[] = {2, 16, 0, 0, 7, 13, 0, 0, 2, 6, 0, 0, 8, 12, 0, 0, 8, 1, 0, 0x80, 0x14, 0};
static const u8 em16_anim5[] = {1, 16, 1, 0, 5, 13, 1, 0, 1, 6, 1, 0, 6, 12, 1, 0, 6, 1, 1, 0x80, 0x14, 0};
static const u8 em16_anim6[] = {0, 16, 0, 0, 3, 13, 0, 0, 0, 6, 0, 0, 4, 12, 0, 0, 4, 1, 0, 0x80, 0x14, 0};
static const u8 em16_anim7[] = {1, 16, 0, 0, 5, 13, 0, 0, 1, 6, 0, 0, 6, 12, 0, 0, 6, 1, 0, 0x80, 0x14, 0};
static const u8 em16_anim8[] = {17, 16, 0, 0, 18, 16, 0, 0, 19, 16, 0, 0, 20, 16, 0, 0x80, 0x10, 0};
static const u8 em16_anim9[] = {13, 16, 1, 0, 14, 16, 1, 0, 15, 16, 1, 0, 16, 16, 1, 0x80, 0x10, 0};
static const u8 em16_anim10[] = {9, 16, 0, 0, 10, 16, 0, 0, 11, 16, 0, 0, 12, 16, 0, 0x80, 0x10, 0};
static const u8 em16_anim11[] = {13, 16, 0, 0, 14, 16, 0, 0, 15, 16, 0, 0, 16, 16, 0, 0x80, 0x10, 0};
static const u8 em16_anim12[] = {25, 15, 0, 0, 26, 6, 0, 1, 26, 255, 0, 0x80};
static const u8 em16_anim13[] = {23, 15, 1, 0, 24, 6, 1, 1, 24, 255, 1, 0x80};
static const u8 em16_anim14[] = {21, 15, 0, 0, 22, 6, 0, 1, 22, 255, 0, 0x80};
static const u8 em16_anim15[] = {23, 15, 0, 0, 24, 6, 0, 1, 24, 255, 0, 0x80};
static const u8 em16_anim16[] = {39, 4, 0, 0, 40, 4, 0, 0x80, 8, 0};
static const u8 em16_anim17[] = {41, 4, 1, 0, 42, 4, 1, 0x80, 8, 0};
static const u8 em16_anim18[] = {41, 4, 0, 0, 42, 4, 0, 0x80, 8, 0};
static const u8 em16_anim19[] = {33, 4, 1, 0, 34, 4, 1, 0x80, 8, 0};
static const u8 em16_anim20[] = {37, 4, 1, 0, 38, 4, 1, 0x80, 8, 0};
static const u8 em16_anim21[] = {35, 4, 1, 0, 36, 4, 1, 0x80, 8, 0};
static const u8 em16_anim22[] = {27, 4, 0, 0, 28, 4, 0, 0x80, 8, 0};
static const u8 em16_anim23[] = {29, 4, 0, 0, 30, 4, 0, 0x80, 8, 0};
static const u8 em16_anim24[] = {29, 4, 1, 0, 30, 4, 1, 0x80, 8, 0};
static const u8 em16_anim25[] = {33, 4, 0, 0, 34, 4, 0, 0x80, 8, 0};
static const u8 em16_anim26[] = {37, 4, 0, 0, 38, 4, 0, 0x80, 8, 0};
static const u8 em16_anim27[] = {35, 4, 0, 0, 36, 4, 0, 0x80, 8, 0};

static const u8 em16_timerTable[] = {0x3c, 0x5a, 0x78, 0x96}; // random wait times for em16_getdir
extern const u8 *const em16_anims[] = {
    em16_anim0, em16_anim1, em16_anim2, em16_anim3, em16_anim4, em16_anim5, em16_anim6, em16_anim7, em16_anim8,
    em16_anim9, em16_anim10, em16_anim11, em16_anim12, em16_anim13, em16_anim14, em16_anim15, em16_anim16,
    em16_anim17, em16_anim18, em16_anim19, em16_anim20, em16_anim21, em16_anim22, em16_anim23, em16_anim24,
    em16_anim25, em16_anim26, em16_anim27,
};

// Per-frame update: runs the handler for the enemy's condition.
void Em16(Entity *e) {
    EnemyFunctionHandler(e, em16_stateTable);
}

// Runs the handler for the current action.
void em16_normal(Entity *e) {
    em16_actionTable[e->action](e);
}

// Hit handler: a hit of kind 4 or more in action 1 or 2 turns it towards the attacker and puts it on alert (action 5).
// Then the shared knockback.
void em16_damage(Entity *e) {
    if (e->action - 1 <= 1 && e->contactFlags > 0x83) {
        e->action = 5;
        e->timer = 0x10;
        if (e->child != NULL) {
            e->child->parent = NULL;
        }
        e->direction = ((e->knockbackDirection ^ 0x10) + 4) & 0x18;
        e->animationState = e->direction >> 3;
        InitAnimationForceUpdate(e, em16_animTable[e->animationState]);
    }
    GenericKnockback(e, em16_stateTable);
}

// Makes the enemy visible, sets the hitbox and a random direction, and starts to look around.
void em16_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em16_hitbox;
    e->direction = Random() & 0x18;
    kyoroSet(e);
}

// Looks around (kyorokyoro), noting a target in range on the side it faces; pauses for 30 frames when the animation
// ends.
void em16_kyoro(Entity *e) {
    Entity *child;

    UpdateAnimationSingleFrame(e);
    if (!frontCheck(e)) {
        return;
    }
    child = FindTargetInRange(e, 0x40, 0x40);
    if (child != NULL) {
        switch (e->animationState) {
        case 0:
            if (child->y.HALF.HI < e->y.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 1:
            if (child->x.HALF.HI > e->x.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 2:
            if (child->y.HALF.HI > e->y.HALF.HI) {
                V(e)->target = child;
            }
            break;
        case 3:
            if (child->x.HALF.HI < e->x.HALF.HI) {
                V(e)->target = child;
            }
            break;
        }
    }
    if (e->frame & 0x80) {
        e->action = 2;
        e->timer = 0x1e;
        InitAnimationForceUpdate(e, e->animationState);
    }
}

// Waits for the timer, then picks the next walk.
void em16_wait(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 3;
    }
}

// em16_getdir (0x0203d1a4): starts the walk action with a random wait time and picks the walk direction: towards the
// target when there is one (rounded to a quarter turn), random otherwise.
void em16_getdir(Entity *e) {
    e->action = 4;
    e->timer = em16_timerTable[Random() & 3];
    if (V(e)->target == NULL) {
        e->direction = Random() & 0x18;
    } else {
        e->direction = (GetFacingDirection(e, V(e)->target) + 4) & 0x18;
    }
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

// em16_move (0x0203d218): walking state; picks a new random direction when the front is blocked, otherwise counts the
// timer down and goes looking (kyoroSet) when it ends.
void em16_move(Entity *e) {
    u8 newDir;
    int animIndex;

    UpdateAnimationSingleFrame(e);
    if (!frontCheck(e)) {
        return;
    }
    if (ProcessMovement0(e) == 0) {
        newDir = Random() & 0x18;
        if (e->direction == newDir) {
            return;
        }
        animIndex = newDir >> 3;
        e->direction = newDir;
        e->animationState = animIndex;
        InitAnimationForceUpdate(e, e->animationState + 8);
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        kyoroSet(e);
    }
}

// Glint (kiran) on alert: after the delay dashes at the target (action 8), or throws a projectile if there is none.
void em16_kiran(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (V(e)->target != NULL) {
        e->action = 8;
        e->speed = 0x200;
        e->attackKnockback = 0x14;
        InitAnimationForceUpdate(e, e->animationState + 8);
    } else {
        e->action = 6;
        e->child = NULL;
        InitAnimationForceUpdate(e, e->animationState + 0xc);
    }
}

// Throw (nage): fires a projectile (tama 7) during the animation; at its end waits for it (action 7), or looks around.
void em16_nage(Entity *e) {
    Entity *tama;

    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        if (e->child != NULL) {
            e->action = 7;
            InitAnimationForceUpdate(e, e->animationState);
        } else {
            kyoroSet(e);
        }
        return;
    }
    if (e->frame == 0) {
        return;
    }
    tama = EmGetTama(e, 7, 0);
    if (tama == NULL) {
        return;
    }
    tama->direction = e->direction;
    tama->parent = e;
    e->frame = 0;
    e->child = tama;
    V(e)->target = NULL;
    V(e)->waitTimer = 0x3c;
}

// Waits while its projectile (child) is out: dashes if a target is set; looks around once the projectile is gone.
void em16_watch(Entity *e) {
    if (e->child != NULL) {
        if (V(e)->target == NULL) {
            return;
        }
        e->action = 8;
        e->speed = 0x200;
        e->attackKnockback = 0x14;
        InitAnimationForceUpdate(e, e->animationState + 8);
    } else {
        kyoroSet(e);
    }
}

// Dashes until it is blocked, then turns round and walks off at speed 0x80.
void em16_dush(Entity *e) {
    UpdateAnimationFourFrames(e);
    if (ProcessMovement0(e) != 0) {
        return;
    }
    e->speed = 0x80;
    e->attackKnockback = 0xc;
    e->direction = e->direction ^ 0x10;
    kyoroSet(e);
}

// Starts to look around (action 1): forgets the target and shows the animation of the facing direction.
void kyoroSet(Entity *e) {
    e->action = 1;
    V(e)->target = NULL;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
}

// Returns 1 while no player is in line ahead, or during the pause after a throw. Else goes on alert (action 5), noting
// a target in range, and returns 0.
BOOL frontCheck(Entity *e) {
    Entity *child;

    if (V(e)->waitTimer == 0) {
        if ((u32)(e->direction | 0x80) == CheckPlayerInLine(e, 0xc)) {
            child = FindTargetInRange(e, 0x38, 0x38);
            if (child != NULL) {
                V(e)->target = child;
                e->timer = 0x1e;
            } else {
                V(e)->target = NULL;
                e->timer = 0x10;
            }
            e->action = 5;
            InitAnimationForceUpdate(e, em16_animTable[e->animationState]);
            return 0;
        }
    } else {
        V(e)->waitTimer--;
    }
    return 1;
}
