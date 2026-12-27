#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em23.h"
#include "actor/enemy/em23_6.h"
#include "engine/player.h"
#include "actor/enemy/em23_4.h"
#include "actor/enemy/em23_3.h"
#include "actor/enemy/em23_5.h"

// Actor em23: floats in the air and follows a player. A player who hits it gets a ring (enrin, type2 1) that follows
// them.

// Per-frame update: type2 0 is the enemy itself, the other is the ring on a player.
void Em23(Entity *e) {
    if (e->type2 == 0) {
        ApplyEnemyEventFlags(e);
        em23_stateTable[GetNextFunction(e)](e);
        fuwafuwa(e);
        UpdateAnimationSingleFrame(e);
        ResolveCollisionLayer(e);
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.drawList = 1;
    } else {
        enrinMove(e);
    }
}

// Normal condition: runs the handler of the current action.
void em23_normal(Entity *e) {
    em23_actionTable[e->action](e);
}

// Damage handler: type 0 blinks away, other types wait again. Puts a ring on the attacking player if they have none,
// then the shared knockback.
void em23_damage(Entity *e) {
    if (e->type != 0) {
        e->action = 1;
    } else {
        e->action = 3;
        e->timer = 0x1e;
        e->statusFlags &= 0x7f;
    }
    if ((playerWork[e->contactedEntity->type].statusFlags & 0x4000) == 0) {
        Entity *child = GetEnemyWork(0x23);
        if (child != NULL) {
            Entity *contacted;
            child->type = e->type;
            child->type2 = 1;
            contacted = e->contactedEntity;
            child->child = contacted;
            playerWork[contacted->type].statusFlags |= 0x4000;
        }
    }
    GenericKnockback(e, em23_stateTable);
}

// Sets up picture and hitbox and picks a random direction.
void em23_init(Entity *e) {
    e->action = 1;
    e->subtimer = Random();
    e->spriteSettings.draw = 1;
    e->hitbox = em23_hitbox;
    e->direction = Random() & 0x1f;
    if (VARS(Vars_em23, e)->respawnDelay != 0) {
        VARS(Vars_em23, e)->respawnDelay = 0x258;
    }
    InitAnimationForceUpdate(e, 0);
}

// Waits for a player in range; later switches to another player when the random choice differs from the target.
void em23_wait(Entity *e) {
    Entity *target;
    if (VARS(Vars_em23_aim, e)->aimTarget != NULL) {
        target = EmGetAimPl();
        if (VARS(Vars_em23_aim, e)->aimTarget == target) {
            return;
        }
        e->action = 2;
        VARS(Vars_em23_aim, e)->aimTarget = target;
        e->direction = GetFacingDirection(e, target);
        return;
    }
    target = FindTargetInRange(e, 0x78, 0x50);
    VARS(Vars_em23_aim, e)->aimTarget = target;
    if (target == NULL) {
        return;
    }
    e->action = 2;
    e->direction = GetFacingDirection(e, target);
}

// Moves towards the target, turning every 8 frames.
void em23_move(Entity *e) {
    if ((frameCounter.frame & 7) == 0) {
        TurnDirectionToward(e, GetDirectionToEntity(e, VARS(Vars_em23_aim, e)->aimTarget));
    }
    ProcessMovement1Reflect(e);
}

// Blinks until timer runs out, then is removed.
void em23_vanish(Entity *e) {
    e->spriteSettings.draw ^= 1;
    e->timer--;
    if (e->timer == 0) {
        PutObjWork(e);
    }
}
