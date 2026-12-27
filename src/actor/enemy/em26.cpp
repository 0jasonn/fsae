#include "engine/functions.h"
#include "actor/enemy/em26.h"
#include "global.h"
#include "actor/enemy/em26_init.h"
#include "engine/player.h"
#include "knife/message/knife_message.h"
#include "types.h"

// Actor em26 (bubble): waits unseen in an area box, hops after a player for a while, and splits into two em27 when
// hurt. A new one comes back later.

// Per-frame update: runs the handler for the enemy's condition, or func_02084ab8 when func_020849c8 returns an object.
void Em26(Entity *e) {
    func_02084700(e);
    Entity *partner = func_020849c8(e);
    if (partner != NULL) {
        if (!(e->statusFlags & 0x80) && e->timer == 1) {
            BubbleReset(e);
        }
        func_02084ab8(e, partner);
        return;
    }
    em26_mainTable[GetNextFunction(e)](e);
}

// Normal condition: runs the handler of the current action.
void em26_normal(Entity *e) {
    em26_normalTable[e->action](e);
}

// Damage handler: unless health is 0 or still 0xc, the enemy splits (action 3); then the shared knockback.
void em26_damage(Entity *e) {
    if (e->health != 0 && e->health != 0xc) {
        e->action = 3;
        e->knockbackDuration = 0;
    }
    GenericKnockback(e, em26_mainTable);
}

// Schedules the respawn and dies.
void em26_die(Entity *e) {
    if (GetEnemyWork(0x26) != NULL) {
        BubbleReset(e);
    }
    EmDie(e);
}

// em26_init (0x020408ac): sets the bubble up; the first time it also records the area box (position and size in
// pixels) it floats in and moves to the cell centre given by type2 / timer.
void em26_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -1;
    e->groundFxOffsetY = 3;
    e->spriteSettings.shadowType = 1;
    e->hitbox = em26_hitbox;
    V(e)->lifeTimer = 0x384;
    if (V(e)->resetTimer == 0) {
        V(e)->resetVal2 = ((e->x.HALF.HI & 0x3f) << 4) + 0x10;
        V(e)->resetVal3 = ((e->y.HALF.HI & 0x3f) << 4) + 0x10;
        V(e)->resetVal0 = areaOrigins[e->areaIndex * 2] + ((e->x.HALF.HI & 0xfc0) >> 2);
        V(e)->resetVal1 = areaOriginsY[e->areaIndex * 2] + ((e->y.HALF.HI & 0xfc0) >> 2);
        e->x.HALF.HI = e->type2 * 16 + 8 + areaOrigins[e->areaIndex * 2];
        e->y.HALF.HI = e->timer * 16 + 8 + areaOriginsY[e->areaIndex * 2];
        ResolveCollisionLayer(e);
    }
    V(e)->homeX = e->x.HALF.HI;
    V(e)->homeY = e->y.HALF.HI;
    InitAnimationForceUpdate(e, 0);
}

// Counts the respawn delay down, then waits for a live player inside the area box on the same layer (by turns in a
// wireless game), appears with an effect and hops at them.
void em26_wait(Entity *e) {
    Entity *target;
    if (V(e)->resetTimer != 0) {
        V(e)->resetTimer--;
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
    } else {
        target = playerWork[frameCounter.frame & 3].entity;
    }
    if (target == NULL) {
        return;
    }
    if ((u32)(target->x.HALF.HI - V(e)->resetVal0) > V(e)->resetVal2 ||
        (u32)(target->y.HALF.HI - V(e)->resetVal1) > V(e)->resetVal3) {
        return;
    }
    if ((target->layer & e->layer) == 0 || target->health == 0) {
        return;
    }
    if (playerKeysPrev[target->type] & 0x1000) {
        return;
    }
    V(e)->target = target;
    e->action = 2;
    e->spriteSettings.draw = 1;
    e->statusFlags |= 0x80;
    e->direction = GetFacingDirection(e, target);
    e->zVelocity = 0x24000;
    target = GetSetWork(0xf, 0xc, 0);
    if (target != NULL) {
        ObjPosCopy(e, target);
    }
}

// Hops after the player for up to 900 frames, then vanishes in smoke and schedules its return.
void em26_move(Entity *e) {
    V(e)->lifeTimer--;
    if (V(e)->lifeTimer == 0) {
        KemuriSet(e);
        BubbleReset(e);
        PutObjWork(e);
        return;
    }
    ProcessMovement2(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) == 0) {
        jumpInit(e);
    }
}

// Splits into two halves (em27) that fly apart, and removes itself.
void em26_div(Entity *e) {
    Entity *leftPart = GetObjWork();
    if (leftPart == NULL) {
        return;
    }
    Entity *rightPart = GetObjWork2(leftPart);
    if (rightPart == NULL) {
        return;
    }
    childInit(e, leftPart);
    leftPart->x.HALF.HI -= 4;
    leftPart->parent = rightPart;
    leftPart->direction = (e->knockbackDirection - 2) & 0x1f;
    childInit(e, rightPart);
    rightPart->x.HALF.HI += 4;
    rightPart->parent = leftPart;
    rightPart->direction = (e->knockbackDirection + 2) & 0x1f;
    Entity *anchor = GetSetWork(0xf, 2, 0);
    if (anchor != NULL) {
        ObjPosCopy(e, anchor);
    }
    PutObjWork(e);
}

extern const s8 em26_jumpDirOffsets[]; // two direction offsets, picked by the low bit of the timer

// Actor field at 0x64: the player the actor jumps towards
typedef struct Vars_JumpTarget {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target;
} Vars_JumpTarget;
#define VJT(e) VARS(Vars_JumpTarget, e)

// Starts a jump towards a player: the target is the local player (single play) or the nearest living player
// (wireless), the direction follows the timer, and the jump sound plays.
void jumpInit(Entity *e) {
    s32 dir;
    s32 found;
    s32 i;
    s32 count;
    u8 timer;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        VJT(e)->target = playerWork[Knife_Single_SinglePlay_GetInstance()[0]].entity;
        dir = GetDirectionToEntity(e, VJT(e)->target);
        timer = e->timer;
        e->timer = timer + 1;
        e->direction = (em26_jumpDirOffsets[timer & 1] + dir) & 0x1f;
    } else {
        found = -1;
        if (VJT(e)->target->health == 0) {
            count = gameState.playerCount;
            for (i = 0; i < count; i++) {
                if (playerWork[i].entity->health != 0) {
                    found = i;
                }
            }
            if (found != -1) {
                VJT(e)->target = playerWork[found].entity;
            }
        }
    }
    dir = GetDirectionToEntity(e, VJT(e)->target);
    timer = e->timer;
    e->timer = timer + 1;
    e->direction = (em26_jumpDirOffsets[timer & 1] + dir) & 0x1f;
    e->zVelocity = 0x1c000;
    EnqueueSFX(0x31);
}

// Creates a new em26 at the home position that waits 600 frames before it can appear.
void BubbleReset(Entity *e) {
    Entity *bubble = GetEnemyWork(0x26);
    if (bubble == NULL) {
        return;
    }
    bubble->x.HALF.HI = V(e)->homeX;
    bubble->y.HALF.HI = V(e)->homeY;
    bubble->areaIndex = e->areaIndex;
    V(bubble)->resetVal0 = V(e)->resetVal0;
    V(bubble)->resetVal1 = V(e)->resetVal1;
    V(bubble)->resetVal2 = V(e)->resetVal2;
    V(bubble)->resetVal3 = V(e)->resetVal3;
    V(bubble)->resetTimer = 0x258;
    ResolveCollisionLayer(bubble);
}

// Sets up one of the two halves (objId 0x27) from the parent and registers it.
void childInit(Entity *parent, Entity *child) {
    child->objKind = 3;
    child->objId = 0x27;
    child->iframes = 0xf8;
    V(child)->target = V(parent)->target;
    V(child)->homeX = V(parent)->homeX;
    V(child)->homeY = V(parent)->homeY;
    V(child)->resetVal0 = V(parent)->resetVal0;
    V(child)->resetVal1 = V(parent)->resetVal1;
    V(child)->resetVal2 = V(parent)->resetVal2;
    V(child)->resetVal3 = V(parent)->resetVal3;
    EmPalamCopy(parent, child);
    RegistObjWork(4, child);
}
