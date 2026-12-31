#include "engine/functions.h"
#include "actor/enemy/em03.h"
#include "global.h"
#include "engine/player.h"

// Actor em03: a hopping enemy that can cling to a player. Two of them can be partners (type2 1), for example the two
// pieces that em07 splits into.

void em03_init(Entity *e);
void em03_wait(Entity *e);
void em03_tame(Entity *e);
void em03_jumpup(Entity *e);
void em03_jumpdown(Entity *e);
void em03_jumpend(Entity *e);
void em03_release(Entity *e);
void em03_normal(Entity *e);

static const u16 em03_collisionMaskByPlayer[] = {0x21a8, 0x21a2, 0x218a, 0x212a};
static const u8 em03_hitbox[] = {0, 0, 3, 2, 2, 3, 2, 2};
static const EntityFunc em03_normalActions[] = {
    em03_init, em03_wait, em03_tame, em03_jumpup, em03_jumpdown, em03_jumpend, em03_kuttsuki, em03_release,
};
static const s8 em03_kuttsukiOffsets[] = {-4, 2, -2, -1, 0, -2, 4, 0, -2, 1, 0, 0, -2, 2, 2, -2};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em03_anim0[] = {0, 8, 0, 0, 3, 8, 0, 0x80, 8, 0};
static const u8 em03_anim1[] = {4, 8, 0, 0, 4, 255, 0, 0x80, 4, 0};
static const u8 em03_anim2[] = {1, 255, 0, 0x80, 4, 0};
static const u8 em03_anim3[] = {2, 255, 0, 0x80, 4, 0};
static const u8 em03_anim4[] = {0, 2, 0, 0, 4, 8, 0, 0, 3, 4, 0, 0, 3, 255, 0, 0x80, 4, 0};
extern const u8 *const em03_anims[] = {em03_anim0, em03_anim1, em03_anim2, em03_anim3, em03_anim4};

static const EntityFunc em03_noHazardActions[] = {
    em03_normal, em03_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};

// Per-frame update: runs the handler for the enemy's condition. Over a pit, water or lava RunEnemyHazard handles the frame
// instead.
void Em03(Entity *e) {
    ApplyEnemyEventFlags(e);
    int hazard = EnemyCheckHazard(e);
    if (hazard != 0) {
        if (!(e->statusFlags & 0x80) && e->timer == 1) {
            aibou_check(e);
        }
        RunEnemyHazard(e, hazard);
    } else {
        em03_noHazardActions[GetNextFunction(e)](e);
    }
}

// Normal condition: runs the handler of the current action.
void em03_normal(Entity *e) {
    em03_normalActions[e->action](e);
}

// em03_damage (0x020385cc): hit by something. A hit with contact flags 0x80 (the partner grabbing it) latches onto the
// attacker: it records the attacker's table entry, starts the carried action (6) and keeps the attacker as child.
// Any other hit goes through the normal knockback.
void em03_damage(Entity *e) {
    Entity *attacker;

    if (e->health == 0) {
        aibou_check(e);
    }
    if (e->contactFlags == 0x80) {
        attacker = e->contactedEntity;
        e->collisionMask = em03_collisionMaskByPlayer[attacker->type];
        e->action = 6;
        e->timer = 0xf0;
        e->groundFxOffsetY = 0;
        e->z.HALF.HI = 0;
        e->child = attacker;
        if (V(e)->unk_6c != 0) {
            V(e)->unk_6c++;
        }
        InitAnimationForceUpdate(e, 0);
    } else {
        GenericKnockback(e, em03_noHazardActions);
    }
}

// Sets up picture and hitbox, picks a player as target and starts a random wait.
void em03_init(Entity *e) {
    e->groundFxOffsetY = 2;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->hitbox = em03_hitbox;
    e->action++;
    e->timer = (Random() & 0x38) + 0x14;
    V(e)->target = EmGetAimPl();
    e->direction = GetFacingDirection(e, V(e)->target);
    InitAnimationForceUpdate(e, 0);
}

// Sits for the random time once it is on the ground, then crouches for a jump.
void em03_wait(Entity *e) {
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 1);
}

// Waits for the crouch animation to end, then jumps towards the target (in single player mode the controlled player).
void em03_tame(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame != 0x80) {
        return;
    }
    e->action++;
    e->zVelocity = 0x18000;
    InitAnimationForceUpdate(e, 2);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u8 playerIndex = *Knife_Single_SinglePlay_GetInstance();
        V(e)->target = playerWork[playerIndex].entity;
    }
    e->direction = GetDirectionToEntity(e, V(e)->target);
    GetCellKindAtEntity(e);
    e->subAction = 0;
}

// Rising part of the jump, with the jump sound at its start; goes on when the upward speed turns negative.
void em03_jumpup(Entity *e) {
    ProcessMovement0(e);
    UpdateGravity(e, 0x2000);
    if (e->subAction == 0) {
        e->subAction++;
        EnqueueSFX(0x31);
    }
    if (e->zVelocity < 0) {
        e->action++;
        InitAnimationForceUpdate(e, 3);
    }
}

// Falling part of the jump, until it lands.
void em03_jumpdown(Entity *e) {
    ProcessMovement0(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 4);
}

// Waits for the landing animation to end, then sits for a random time again.
void em03_jumpend(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame != 0x80) {
        return;
    }
    e->action = 1;
    e->timer = (Random() & 0x38) + 0x14;
    InitAnimationForceUpdate(e, 0);
}

// em03_kuttsuki (0x0203888c): stuck on the player (child). The attacker's key presses shake it off faster; while it still
// holds, it follows the player with a small wobble and flags the player slot as caught. When the timer runs out or the
// player is hit/knocked (action 2 or 0xf) it lets go with a hop away.
void em03_kuttsuki(Entity *e) {
    Entity *child;

    if (V(e)->unk_6c != 0) {
        V(e)->unk_6c++;
    }
    e->timer--;
    if (playerKeys[e->type] & 0xcf3) {
        if (e->timer < 8) {
            e->timer = 0;
        } else {
            e->timer -= 8;
        }
    }
    child = e->child;
    if (child->action != 2 && child->action != 0xf && e->timer != 0) {
        playerWork[child->type].itemsBlocked |= 0x80;
        playerWork[child->type].speedFlags = 1;
        ObjPosCopy(child, e);
        e->x.HALF.HI += em03_kuttsukiOffsets[(frameCounter.frame & 0x1c) >> 1];
        e->y.HALF.HI += em03_kuttsukiOffsets[((frameCounter.frame & 0x1c) >> 1) + 1];
        e->drawFlags.sortPriority = 3;
    } else if (playerWork[e->type2].jumpStatus == 0) {
        e->action++;
        e->groundFxOffsetY = 2;
        e->direction = ((e->child->animationState & 6) ^ 4) << 2;
        e->speed += 0x40;
        e->zVelocity = 0x1c000;
        e->iframes = 0xdc;
        e->collisionMask = 0x21ff;
        playerWork[e->child->type].itemsBlocked = 0;
    }
}

// Hops away after letting go of a player and plays the landing animation when it reaches the ground.
void em03_release(Entity *e) {
    ProcessMovement0(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    e->action = 5;
    e->speed -= 0x40;
    e->drawFlags.sortPriority = 2;
    InitAnimationForceUpdate(e, 4);
}

// When one of a pair of partners (aibou) with type2 1 dies or gives up, clears its spawnSlot and unpairs the other, so
// that only the remaining one still counts for the spawner.
void aibou_check(Entity *e) {
    if (e->linkedEntity == 0) {
        return;
    }
    Entity *parentEntity = e->parent;
    if (parentEntity == 0) {
        return;
    }
    if (e->type2 == 1) {
        e->spawnSlot = 0;
        parentEntity->type2 = 0;
    }
}
