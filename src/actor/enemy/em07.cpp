#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"

// Actor em07: walks, jumps at a player, can vanish, and splits into two em03 when hurt.

void em07_normal(Entity *e);
void em07_damage(Entity *e);
void em07_init(Entity *e);
void em07_moveInit(Entity *e);
void em07_move(Entity *e);
void em07_tame(Entity *e);
void em07_jump(Entity *e);
void em07_land(Entity *e);
void em07_vanish(Entity *e);
void em07_hide(Entity *e);
void em07_appear(Entity *e);
void em07_div(Entity *e);

static const EntityFunc em07_actions[] = {em07_normal, em07_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em07_hitbox[] = {0, 0, 6, 3, 3, 4, 4, 3};
static const u8 em07_moveChoices[] = {0, 1, 2, 0, 1, 0, 1, 1};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em07_anim0[] = {0, 8, 0, 0, 1, 8, 0, 0x80, 8, 0};
static const u8 em07_anim1[] = {0, 7, 0, 0, 1, 8, 0, 0, 2, 7, 0, 0, 2, 255, 0, 0x80};
static const u8 em07_anim2[] = {3, 5, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0, 6, 5, 0, 0, 7, 5, 0, 0, 7, 255, 0, 0x80};
static const u8 em07_anim3[] = {8, 5, 0, 0, 0, 8, 0, 0, 1, 8, 0, 0, 1, 255, 0, 0x80};
static const u8 em07_anim4[] = {
    0, 7, 0, 0, 1, 7, 0, 0, 8, 7, 0, 0, 9, 7, 0, 0, 10, 7, 0, 1, 11, 7, 0, 0,
    12, 7, 0, 0, 13, 7, 0, 0, 13, 255, 0, 0x80,
};
static const u8 em07_anim5[] = {
    13, 7, 0, 0, 12, 7, 0, 0, 11, 7, 0, 0, 10, 7, 0, 0, 9, 7, 0, 1, 8, 7, 0, 0,
    1, 7, 0, 0, 1, 255, 0, 0x80,
};

static const EntityFunc em07_normalActions[] = {
    em07_init, em07_moveInit, em07_move, em07_tame, em07_jump, em07_land, em07_vanish, em07_hide, em07_appear,
    em07_div,
};
extern const u8 *const em07_anims[] = {em07_anim0, em07_anim1, em07_anim2, em07_anim3, em07_anim4, em07_anim5};

// Per-frame update: runs the handler for the enemy's condition (em07_actions).
void em07_main(Entity *e) {
    EnemyFunctionHandler(e, em07_actions);
}

// Normal condition: runs the handler of the current action.
void em07_normal(Entity *e) {
    em07_normalActions[e->action](e);
}

// Damage handler: if the enemy is still alive but lost health, it splits (action 9), otherwise the shared knockback
// runs.
void em07_damage(Entity *e) {
    if (e->health != 0 && VB(e)->lastHealth != e->health) {
        e->action = 9;
        return;
    }
    GenericKnockback(e, em07_actions);
}

// Sets up picture and hitbox, remembers the health and picks a player as target.
void em07_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em07_hitbox;
    VB(e)->lastHealth = e->health;
    InitAnimationForceUpdate(e, 0);
    e->action++;
    e->child = playerWork[0].entity;
    VB(e)->target = EmGetAimPl();
    e->direction = GetFacingDirection(e, VB(e)->target);
}

// Starts a walk of 32 to 80 frames.
void em07_moveInit(Entity *e) {
    e->action++;
    e->timer = (Random() & 0x30) + 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Walks; when the timer runs out, picks by em07_moveChoices whether to walk on, jump or vanish.
void em07_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    switch (em07_moveChoices[Random() & 7]) {
    case 0:
        e->timer = (Random() & 0x30) + 0x20;
        return;
    case 1:
        e->action++;
        InitAnimationForceUpdate(e, 1);
        return;
    default:
        e->action = 6;
        InitAnimationForceUpdate(e, 4);
        return;
    }
}

// Crouches, then jumps towards the target (in single player mode the controlled player).
void em07_tame(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->zVelocity = 0x12000;
    e->z.HALF.HI = -8;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u8 playerIndex = *Knife_Single_SinglePlay_GetInstance();
        VB(e)->target = playerWork[playerIndex].entity;
    }
    e->direction = GetDirectionToEntity(e, VB(e)->target);
    InitAnimationForceUpdate(e, 2);
    EnqueueSFX(0x31);
}

// Moves through the air until it lands.
void em07_jump(Entity *e) {
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 3);
}

// After the landing animation it either walks again or jumps once more.
void em07_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    if (Random() & 1) {
        e->action = 1;
        return;
    }
    e->action = 3;
    InitAnimationForceUpdate(e, 1);
}

// Plays the vanishing animation (no hits from frame 1 on), then stays hidden for 30 to 142 frames.
void em07_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        e->frame = 0;
        e->statusFlags &= 0x7f;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->timer = (Random() & 0x70) + 0x1e;
    e->spriteSettings.draw = 0;
}

// Waits while hidden, then starts the appear animation.
void em07_hide(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 5);
}

// Plays the appear animation, switching hits back on at frame 1, then walks again.
void em07_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        e->frame = 0;
        e->statusFlags |= 0x80;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    InitAnimationForceUpdate(e, 0);
}

// Splits into two em03 that are partners of each other, adds them to the spawner's count, spawns an effect and removes
// itself.
void em07_div(Entity *e) {
    s8 count = 0;
    Entity *pieceA = GetEnemyWork(3);
    if (pieceA != NULL) {
        pieceA->z.HALF.HI = 0;
        pieceA->iframes = 0xf0;
        count++;
    }
    Entity *pieceB = GetEnemyWork(3);
    if (pieceB != NULL) {
        pieceB->z.HALF.HI = 0;
        pieceB->iframes = 0xf0;
        count++;
    }
    EmDivPosSet(e, pieceA, pieceB);
    if (count == 2) {
        pieceA->parent = pieceB;
        pieceA->type2 = 1;
        pieceB->parent = pieceA;
        pieceB->type2 = 1;
    }
    if (e->linkedEntity != NULL) {
        VARS(Vars_Target, e->linkedEntity)->pieceCount += (u16)count;
    }
    Entity *fx = GetSetWork(0xf, 2, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    PutObjWork(e);
}
