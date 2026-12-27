#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "actor/enemy/em27.h"
#include "actor/enemy/em28.h"
#include "actor/enemy/em28_dush.h"
#include "actor/enemy/em28_dir.h"

// Actor em28: em28_normal, em28_damage, em28_init, em28_getdir, em28_move, em28_wait, em28_dushInit, em28_dush,
// em28_attack, em28_attackwait, plCheck, dushInit, bgcheck, getDushDir, swordMgr.

extern const EntityFunc em28_normalActions[]; // per action function table of em28

// em28_normal (0x02040f34): counts the idle timer, starts a dash when a player is ready, runs the action function,
// updates the sword and claims the shared player slot in em28_claim when the game is not in wireless mode.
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

void em28_getdir(Entity *e) {
    e->action = 2;
    e->timer = 0x3c;
    e->unk_6c[8] = 0x3c;
    e->subtimer = 4;
    e->direction = Random() & 0x18;
    e->animationState = e->direction >> 3;
    InitAnimationForceUpdate(e, e->animationState);
}

// em28_move (0x0204112c): counts down the pause, saves the time spent, then resumes in action 3.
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

// em28_wait (0x02041180): steps through the subtimer phases of a turn.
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

// em28_dush (0x02041244): the dash. When a dash direction is found it moves to action 6 and plays the dash pose;
// otherwise, unless the sprite has been stopped, it turns: either straight back, or (first time) towards the target.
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
            diff = (func_02086220(target->x.HALF.HI - e->x.HALF.HI, target->y.HALF.HI - e->y.HALF.HI) - startDir * 8) & 0xff;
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

// em28_attack (0x02041344): switches to action 7 when the attack frame ends; sets unk_3f otherwise.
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

// em28_attackwait (0x0204138c): when the idle timer runs out, moves at speed 0x100 in action 1.
void em28_attackwait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 1;
    e->speed = 0x100;
    V(e)->idleTimer = 0x3c;
}

// plCheck (0x020413bc): allocates a 0x68-byte child and returns it only when no
// other player claims it. Returns NULL otherwise.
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

extern const void *em28_swordHitboxes[];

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
