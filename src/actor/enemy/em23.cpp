#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em23_6.h"
#include "engine/player.h"
#include "actor/enemy/em23_3.h"
#include "actor/enemy/em23_5.h"
#include "engine/frame_counter.h"
#include "actor/enemy/em24.h"

// Actor em23: floats in the air and follows a player. A player who hits it gets a ring (enrin, type2 1) that follows
// them.

void em23_init(Entity *e);
void em23_wait(Entity *e);
void em23_move(Entity *e);
void em23_vanish(Entity *e);
void em23_normal(Entity *e);
void em23_damage(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em23_anim0[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0x80, 0x10, 0};
static const u8 em23_anim1[] = {4, 4, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0, 7, 4, 0, 0x80, 0x10, 0};

// Z offset of fuwafuwa, indexed by (frameCounter + subtimer) & 0xf >> 2
static const s8 fuwafuwaTable[] = {-2, -3, -2, -1};
static const EntityFunc em23_actionTable[] = {em23_init, em23_wait, em23_move, em23_vanish}; // index = e->action
static const u8 em23_hitbox[] = {0, 0, 4, 4, 4, 4, 6, 6};
// State table of em23 (GenericKnockback and Em23)
static const EntityFunc em23_stateTable[] = {
    em23_normal, em23_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};
extern const u8 *const em23_anims[] = {em23_anim0, em23_anim1};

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

// Field of the child entity (a player, its index is child->type) that enrin follows.
typedef struct Vars_enrinChild {
    /* 00 */ u8 unk_00[0x72];
    /* 72 */ u16 followTimer; // frames the child is still followed, 0 when it is gone
} Vars_enrinChild;

#define CHILD_VARS(e) VARS(Vars_enrinChild, e)

// Follows the child: copies its position, sprite bits and the timer-based flag, drops the child's status bit 0x4000
// and removes itself when the child's timer is out.
void enrinMove(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->statusFlags = 0;
        e->drawFlags.sortPriority = 3;
        InitAnimationForceUpdate(e, 1);
    }
    ObjPosCopy(e->child, e);
    e->z.HALF.HI -= 4;
    UpdateAnimationSingleFrame(e);
    if (CHILD_VARS(e->child)->followTimer != 0) {
        if (e->child->action != 2) {
            e->spriteSettings.oamPriority = e->child->spriteSettings.oamPriority;
            e->spriteSettings.drawList = e->child->spriteSettings.drawList;
        } else {
            e->spriteSettings.oamPriority = 1;
            e->spriteSettings.drawList = 1;
        }
        if (CHILD_VARS(e->child)->followTimer >= 0x3c) {
            e->spriteSettings.draw = 1;
            return;
        }
        e->spriteSettings.draw ^= 1;
    } else {
        playerWork[e->child->type].statusFlags &= 0xbfff;
        PutObjWork(e);
    }
}

// Floating bob (fuwafuwa): sets the height from fuwafuwaTable, one step every 4 frames, shifted by subtimer.
void fuwafuwa(Entity *e) {
    s32 phase = (frameCounter.frame + e->subtimer) & 0xf;
    if ((phase & 3) == 0) {
        e->z.HALF.HI = fuwafuwaTable[phase >> 2];
    }
}
