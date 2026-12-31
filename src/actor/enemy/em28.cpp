#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "actor/enemy/em28.h"
#include "actor/enemy/em28_dush.h"
#include "actor/enemy/em28_dir.h"

// Actor em28: a sword carrier (tama 9) that paces back and forth, chases a player who comes near and attacks.

void em28_normal(Entity *e);
void em28_move(Entity *e);
void em28_wait(Entity *e);
void em28_dushInit(Entity *e);
void em28_attack(Entity *e);

static const u8 em28_swordHitbox10[] = {0xa, 0xfa, 0, 0, 0, 0, 6, 4};
static const u8 em28_swordHitbox18[] = {0xee, 8, 0, 0, 0, 0, 4, 6};
static const u8 em28_swordHitbox19[] = {0xf6, 0xc, 0, 0, 0, 0, 4, 4};
static const u8 em28_swordHitbox6[] = {0x10, 0xe9, 0, 0, 0, 0, 4, 6};
static const u8 em28_swordHitbox13[] = {0xf2, 6, 0, 0, 0, 0, 6, 8};
static const u8 em28_swordHitbox5[] = {0xf8, 0xec, 0, 0, 0, 0, 6, 3};
static const u8 em28_swordHitbox14[] = {0xde, 0xf9, 0, 0, 0, 0, 4, 3};
static UnkStruct_021348cc em28_claim;
static const u8 em28_swordHitbox17[] = {0xe8, 0xfe, 0, 0, 0, 0, 4, 4};
static const u8 em28_swordHitbox12[] = {0xfa, 0x10, 0, 0, 0, 0, 6, 4};
static const u8 em28_swordHitbox15[] = {8, 0xec, 0, 0, 0, 0, 6, 3};
static const u8 em28_swordHitbox9[] = {10, 12, 0, 0, 0, 0, 4, 4};
static const EntityFunc em28_actions[] = {em28_normal, em28_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em28_hitbox[] = {0, 0, 4, 2, 2, 4, 6, 6};
static const u8 em28_swordHitbox0[] = {0xf2, 0xfc, 0, 0, 0, 0, 6, 4};
static const u8 em28_swordHitbox1[] = {0xf8, 0xe8, 0, 0, 0, 0, 6, 6};
static const u8 em28_swordHitbox2[] = {7, 0xe4, 0, 0, 0, 0, 4, 4};
static const u8 em28_swordHitbox3[] = {0x10, 0xea, 0, 0, 0, 0, 6, 4};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em28_anim0[] = {18, 10, 0, 0x40, 19, 10, 0, 0x40, 20, 10, 0, 0x40, 21, 10, 0, 0xc0, 0x10, 0};
static const u8 em28_anim1[] = {29, 10, 1, 0x40, 30, 10, 1, 0x40, 31, 10, 1, 0x40, 32, 10, 1, 0xc0, 0x10, 0};
static const u8 em28_anim2[] = {7, 10, 0, 0x40, 8, 10, 0, 0x40, 9, 10, 0, 0x40, 10, 10, 0, 0xc0, 0x10, 0};
static const u8 em28_anim3[] = {29, 10, 0, 0x40, 30, 10, 0, 0x40, 31, 10, 0, 0x40, 32, 10, 0, 0xc0, 0x10, 0};
static const u8 em28_anim4[] = {
    11, 1, 0, 0, 12, 4, 0, 0, 13, 6, 0, 1, 13, 2, 0, 2, 14, 2, 0, 3, 15, 2, 0, 4,
    16, 24, 0, 5, 17, 4, 0, 0, 17, 255, 0, 0x80,
};
static const u8 em28_anim5[] = {
    22, 1, 1, 0, 23, 4, 1, 0, 24, 8, 1, 1, 25, 2, 1, 2, 26, 2, 1, 3, 27, 10, 1, 4,
    27, 24, 1, 5, 28, 4, 1, 0, 28, 255, 1, 0x80,
};
static const u8 em28_anim6[] = {
    0, 1, 0, 0, 1, 4, 0, 0, 2, 6, 0, 1, 2, 2, 0, 2, 3, 2, 0, 3, 4, 2, 0, 4,
    5, 24, 0, 5, 6, 4, 0, 0, 6, 255, 0, 0x80,
};
static const u8 em28_anim7[] = {
    22, 1, 0, 0, 23, 4, 0, 0, 24, 8, 0, 1, 25, 2, 0, 2, 26, 2, 0, 3, 27, 10, 0, 4,
    27, 24, 0, 5, 28, 4, 0, 0, 28, 255, 0, 0x80,
};

static const u8 em28_swordHitbox4[] = {0x1a, 0xf6, 0, 0, 0, 0, 4, 3};
static const u8 em28_swordHitbox7[] = {0x18, 0xfe, 0, 0, 0, 0, 4, 4};
static const u8 em28_swordHitbox8[] = {18, 8, 0, 0, 0, 0, 4, 6};
static const u8 em28_swordHitbox16[] = {0xf0, 0xe9, 0, 0, 0, 0, 4, 6};
static const u8 em28_swordHitbox11[] = {8, 12, 0, 0, 0, 0, 6, 6};
static const void *const em28_swordHitboxes[] = {
    em28_swordHitbox0, em28_swordHitbox1, em28_swordHitbox2, em28_swordHitbox3, em28_swordHitbox4, em28_swordHitbox5,
    em28_swordHitbox6, em28_swordHitbox7, em28_swordHitbox8, em28_swordHitbox9, em28_swordHitbox10,
    em28_swordHitbox11, em28_swordHitbox12, em28_swordHitbox13, em28_swordHitbox14, em28_swordHitbox15,
    em28_swordHitbox16, em28_swordHitbox17, em28_swordHitbox18, em28_swordHitbox19,
};
extern const u8 *const em28_anims[] = {
    em28_anim0, em28_anim1, em28_anim2, em28_anim3, em28_anim4, em28_anim5, em28_anim6, em28_anim7,
};

// Per action function table of em28
static const EntityFunc em28_normalActions[] = {
    em28_init, em28_getdir, em28_move, em28_wait, em28_dushInit, em28_dush, em28_attack, em28_attackwait,
};

// Per-frame update of em28: runs the handler for the enemy's condition.
void Em28(Entity *e) {
    EnemyFunctionHandler(e, em28_actions);
}

// Normal condition: after the pause, starts a chase when a player is near, runs the current action and places the
// sword. In single player mode a switch of player blocks new chases for 120 frames.
void em28_normal(Entity *e) {
    Entity *child;

    if (e->action != 0) {
        if (V(e)->idleTimer != 0) {
            V(e)->idleTimer = V(e)->idleTimer - 1;
        } else if (e->action < 4) {
            child = plCheck(e);
            if (child != NULL) {
                dushInit(e, child);
            }
        }
        EmMagneMove(e, 0x80);
    }

    em28_normalActions[e->action](e);
    swordMgr(e);

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (em28_claim.lastControlledPlayer != *Knife_Single_SinglePlay_GetInstance()) {
            u8 fresh = *Knife_Single_SinglePlay_GetInstance();
            em28_claim.claimed = 0x78;
            em28_claim.lastControlledPlayer = fresh;
        }
    }

    if (em28_claim.claimed != 0) {
        em28_claim.claimed = em28_claim.claimed - 1;
    }
}

// em28_damage, 0x02040ff8. A hit by a player below index 3 remembers that player's entity (the local one in a
// single player game) before the common knockback runs.
void em28_damage(Entity *e) {
    if (e->contactedEntity->type < 3) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            V(e)->target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        } else {
            V(e)->target = playerWork[e->contactedEntity->type].entity;
        }
    }
    GenericKnockback(e, em28_actions);
}

// Creates the sword object and sets up picture and hitbox.
void em28_init(Entity *e) {
    Entity *child = GetTamaWork2(9);
    if (child == NULL) {
        return;
    }
    child->parent = e;
    e->child = child;
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->statusFlags |= 0x80;
    e->hitbox = em28_hitbox;
    e->timer = 0x64;
    em28_claim.claimed = 0;
    em28_claim.lastControlledPlayer = 0;
    InitAnimationForceUpdate(e, 0);
}

// Takes a new random main direction and starts pacing that way for 60 frames.
void em28_getdir(Entity *e) {
    e->action = 2;
    e->timer = 0x3c;
    e->unk_6c[8] = 0x3c;
    e->subtimer = 4;
    e->direction = Random() & 0x18;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}

// Walks for timer frames or until blocked, notes how long it walked in restTimer, then stops for 30 frames.
void em28_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    u8 contact;
    if (--e->timer != 0) {
        contact = ProcessMovement0(e);
        if (contact != 0) {
            return;
        }
    }
    if (contact == 0) {
        V(e)->restTimer = 0x3c - e->timer;
    }
    e->action = 3;
    e->timer = 0x1e;
}

// After each stop: walks back over the same stretch (subtimer counts the legs), then picks a new direction.
void em28_wait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    switch (--e->subtimer) {
        case 0:
            e->action = 1;
            return;
        case 1:
        case 3:
            e->action = 2;
            e->timer = V(e)->restTimer;
            e->direction ^= 0x10;
            e->animationState = e->direction >> 3;
            InitAnimationForceUpdate(e, e->animationState);
            return;
        case 2:
            V(e)->restTimer = 0x3c;
            break;
        default:
            break;
    }
    u8 restTime = V(e)->restTimer;
    e->action = 2;
    e->timer = restTime;
}

// em28_dushInit (0x02041220): after the delay, switches to action 5 at speed 0x120.
void em28_dushInit(Entity *e) {
    if (--e->timer == 0) {
        e->action = 5;
        e->speed = 0x120;
    }
}

// Chase: attacks once the target is close. When blocked it goes a quarter turn towards the target's side, and turns
// around if blocked again.
void em28_dush(Entity *e) {
    Entity *target;
    u8 startDir;
    int diff;
    if (getDushDir(e) != 0) {
        e->action = 6;
        e->timer = 0x3c;
        InitAnimationForceUpdate(e, e->animationState + 4);
        return;
    }
    if (ProcessMovement0(e) == 0) {
        if (V(e)->turnActive != 0) {
            e->direction ^= 0x10;
            e->animationState = e->direction >> 3;
            InitAnimationForceUpdate(e, e->animationState);
        } else {
            startDir = e->direction;
            V(e)->turnActive = 1;
            V(e)->turnTimeout = 0x12c;
            target = V(e)->target;
            V(e)->turnStartDir = startDir;
            diff = (CalculateAngle(target->x.HALF.HI - e->x.HALF.HI, target->y.HALF.HI - e->y.HALF.HI) - startDir * 8) & 0xff;
            if (diff < 0x80) {
                e->direction = (startDir + 8) & 0x18;
            } else {
                e->direction = (startDir - 8) & 0x18;
            }
            InitAnimationForceUpdate(e, e->animationState = e->direction >> 3);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Attack animation: hitType 0x3c while the sword is out (frame not 0), 0x3b else; when it ends, goes on to the pause.
void em28_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 7;
        InitAnimationForceUpdate(e, e->animationState);
        return;
    }
    if (e->frame != 0) {
        e->hitType = 0x3c;
    } else {
        e->hitType = 0x3b;
    }
}

// Waits out the timer, then paces again, with no new chase for 60 frames.
void em28_attackwait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 1;
    e->speed = 0x100;
    V(e)->idleTimer = 0x3c;
}

// Returns the player to chase: one in range (0x68) that is free and, in single player mode, is the controlled one.
Entity *plCheck(Entity *e) {
    Entity *child = FindTargetInRange(e, 0x68, 0x40);
    if (child == NULL) {
        return NULL;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (child != playerWork[*Knife_Single_SinglePlay_GetInstance()].entity) {
            return NULL;
        }
        if (em28_claim.claimed != 0) {
            return NULL;
        }
    }
    if (playerWork[child->type].statusFlags & 0x1091) {
        return NULL;
    }
    return child;
}

// dushInit (0x02041458): enters action 4 facing the target.
void dushInit(Entity *e, Entity *target) {
    e->action = 4;
    e->timer = 8;
    V(e)->target = target;
    e->direction = GetFacingDirection(e, target);
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}

// bgcheck (0x02041498): 1 when both probe points on the leading edge of the hitbox, for the given direction
// (direction >> 3 selects up, right, down or left), are free of walls.
int bgcheck(Entity *e, u8 direction) {
    const Hitbox *box;
    u16 x1;
    u16 y1;
    u16 x2;
    u16 y2;
    switch (direction >> 3) {
        case 0:
            box = (const Hitbox *)e->hitbox;
            x1 = e->x.HALF.HI + box->frontHalfWidth;
            x2 = e->x.HALF.HI - box->frontHalfWidth;
            y1 = y2 = e->y.HALF.HI - box->frontHalfHeight;
            break;
        case 1:
            box = (const Hitbox *)e->hitbox;
            x1 = x2 = e->x.HALF.HI + box->sideHalfWidth;
            y1 = e->y.HALF.HI - box->sideHalfHeight;
            y2 = e->y.HALF.HI + box->sideHalfHeight;
            break;
        case 2:
            box = (const Hitbox *)e->hitbox;
            x1 = e->x.HALF.HI + box->frontHalfWidth;
            x2 = e->x.HALF.HI - box->frontHalfWidth;
            y1 = y2 = e->y.HALF.HI + box->frontHalfHeight;
            break;
        case 3:
            box = (const Hitbox *)e->hitbox;
            x1 = x2 = e->x.HALF.HI - box->sideHalfWidth;
            y1 = e->y.HALF.HI - box->sideHalfHeight;
            y2 = e->y.HALF.HI + box->sideHalfHeight;
            break;
    }
    if (GetCollisionData(((x1 - mapState.originX) >> 4) | (((y1 - mapState.originY) >> 4) << 6), e->layer) != 0 ||
        GetCollisionData(((x2 - mapState.originX) >> 4) | (((y2 - mapState.originY) >> 4) << 6), e->layer) != 0) {
        return 0;
    }
    return 1;
}

// getDushDir (0x020415f4): the dash direction check of em28. Returns 1 when the target stands within 0x14 pixels;
// otherwise it tracks the target's direction (re-aiming every 8 frames, or finishing a turn that is blocked or done).
int getDushDir(Entity *e) {
    u8 facing;
    u8 dir;
    if ((playerKeysPrev[V(e)->target->type] & 0x1000) != 0 || V(e)->target->health == 0) {
        em28_getdir(e);
        return 0;
    }
    if ((u16)(e->x.HALF.HI - V(e)->target->x.HALF.HI + 0x14) <= 0x28 && (u16)(e->y.HALF.HI - V(e)->target->y.HALF.HI + 0x14) <= 0x28) {
        return 1;
    }
    if (V(e)->turnActive != 0) {
        facing = GetFacingDirection(e, V(e)->target);
        if (((V(e)->turnStartDir - facing + 8) & 0x1f) > 0x10) {
            V(e)->turnActive = 0;
            V(e)->retargetDelay = 8;
            dir = (facing + 4) & 0x18;
            e->direction = dir;
            InitAnimationForceUpdate(e, e->animationState = dir >> 3);
        } else if (bgcheck(e, V(e)->turnStartDir) != 0) {
            V(e)->turnActive = 0;
            V(e)->retargetDelay = 8;
            dir = V(e)->turnStartDir;
            e->direction = dir;
            InitAnimationForceUpdate(e, e->animationState = dir >> 3);
        } else {
            V(e)->turnTimeout--;
            if (V(e)->turnTimeout == 0) {
                e->action = 1;
            }
        }
    } else if (V(e)->retargetDelay != 0) {
        V(e)->retargetDelay--;
    } else {
        V(e)->retargetDelay = 8;
        dir = (GetFacingDirection(e, V(e)->target) + 4) & 0x18;
        e->direction = dir;
        if (dir >> 3 != e->animationState) {
            InitAnimationForceUpdate(e, e->animationState = dir >> 3);
        }
    }
    return 0;
}

// swordMgr (0x02041774): picks the child's hitbox from the animation state and frame.
void swordMgr(Entity *e) {
    if (e->child == NULL) {
        return;
    }
    ObjPosCopy(e, e->child);
    if ((e->frame & 7) == 0) {
        e->child->statusFlags &= 0x7f;
        return;
    }
    e->child->statusFlags |= 0x80;
    e->child->hitbox = em28_swordHitboxes[e->animationState * 5 + (e->frame & 7) - 1];
}
