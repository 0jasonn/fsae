#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "engine/player.h"
#include "types.h"
#include "actor/enemy/em1d_possess.h"

// Actor em1d: flies about, chases a player, and when a player grabs at it, hangs on them and takes health until shaken
// off.

typedef struct Vars_Em1d {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u16 grabTimer;     // 0x1e when the enemy grabs the player
    /* 72 */ u16 recoverTimer;  // 0x78 after a grab
} Vars_Em1d;

void em1d_normal(Entity *e);
void em1d_damage(Entity *e);
void em1d_buttobi(Entity *e);
void em1d_init(Entity *e);
void em1d_getdir(Entity *e);
void em1d_aimmove(Entity *e);
void em1d_rndmove(Entity *e);
void em1d_possess(Entity *e);

// Indexed by GetNextFunction(e)
static const EntityFunc em1d_actions[] = {em1d_normal, em1d_damage, em1d_buttobi, EmDie, GenericConfused, EnemyVanish};
// Indexed by e->action
static const EntityFunc em1d_normalActions[] = {em1d_init, em1d_getdir, em1d_aimmove, em1d_rndmove, em1d_possess};
static const u8 em1d_hitbox[] = {0, 2, 4, 2, 2, 4, 4, 4};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1d_anim0[] = {
    0, 12, 1, 0, 2, 12, 1, 0, 4, 12, 1, 0, 6, 11, 1, 0, 6, 1, 1, 1, 8, 12, 1, 0,
    10, 12, 1, 0, 12, 12, 1, 0, 14, 12, 1, 0, 0x24, 0,
};
static const u8 em1d_anim1[] = {
    0, 12, 0, 0, 2, 12, 0, 0, 4, 12, 0, 0, 6, 11, 0, 0, 6, 1, 0, 1, 8, 12, 0, 0,
    10, 12, 0, 0, 12, 12, 0, 0, 14, 12, 0, 0, 0x24, 0,
};
static const u8 em1d_anim2[] = {16, 12, 1, 0, 18, 12, 1, 0, 20, 12, 1, 0, 22, 12, 1, 0x80, 0x10, 0};
static const u8 em1d_anim3[] = {16, 12, 0, 0, 18, 12, 0, 0, 20, 12, 0, 0, 22, 12, 0, 0x80, 0x10, 0};
static const u8 em1d_anim4[] = {37, 8, 0, 0, 36, 255, 0, 0x80, 4, 0};
static const u8 em1d_anim5[] = {37, 8, 1, 0, 36, 255, 1, 0x80, 4, 0};
static const u8 em1d_anim6[] = {
    24, 3, 0, 0, 25, 3, 0, 0, 26, 3, 0, 2, 27, 3, 0, 2, 29, 2, 0, 2, 28, 3, 0, 0,
    30, 3, 0, 2, 31, 3, 0, 2, 33, 2, 0, 2, 32, 3, 0, 0, 34, 255, 0, 0x82, 4, 0,
};
extern const u8 *const em1d_anims[] = {
    em1d_anim0, em1d_anim1, em1d_anim2, em1d_anim3, em1d_anim4, em1d_anim5, em1d_anim6,
};

// Per-frame update: runs the handler for the enemy's condition and draws no shadow while it hangs on a player.
void Em1d(Entity *e) {
    u8 actionIndex;

    ApplyEnemyEventFlags(e);
    actionIndex = GetNextFunction(e);
    em1d_actions[actionIndex](e);
    ResolveCollisionLayer(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
    if (actionIndex == 0 && e->action == 4) {
        e->groundFxOffsetY = 0;
    } else {
        e->groundFxOffsetY = 4;
    }
}

// Normal condition: runs the handler of the current action.
void em1d_normal(Entity *e) {
    em1d_normalActions[e->action](e);
}

// Damage handler. Contact of kind 0x80 by a player who is free makes it hang on them; any other hit makes it let go and
// be knocked back.
void em1d_damage(Entity *e) {
    Vars_Em1d *vars = VARS(Vars_Em1d, e);
    Entity *hitter;
    PlayerData *player;
    u8 anim;

    if (e->contactFlags == 0x80) {
        hitter = e->contactedEntity;
        player = &playerWork[hitter->type];
        if (player->swimState == 0 && (player->statusFlags & 0xc80) == 0) {
            e->child = hitter;
            e->collisionMask = 0x1aa ^ (1 << (hitter->type * 2 + 1));
            e->action = 4;
            vars->grabTimer = 0x1e;
            vars->recoverTimer = 0x78;
            InitAnimationForceUpdate(e, 6);
        }
    } else {
        if (e->action == 4) {
            e->action = 1;
            e->collisionMask = 0x21ff;
            e->layer |= 0xc000;
            UpdateSpriteForCollisionLayer(e);
        }
        e->knockbackDuration = 0x18;
        anim = ((e->direction >> 4) + 4) & 0xff;
        InitAnimationForceUpdate(e, anim);
    }
    GenericKnockback(e, em1d_actions);
}

Entity *gieniGetAimPl(void);   // original gieniGetAimPl()
void seqset(Entity *e, int baseAnim);      // original seqset(OBJ_WORK_*, int)

// Knockback: plays the hit animation; on the last frame of it the normal animation is restored (not while it hangs on a
// player).
void em1d_buttobi(Entity *e) {
    UpdateAnimationSingleFrame(e);
    KnockbackMoveFlying(e);
    if (e->knockbackDuration != 1) {
        return;
    }
    if (e->action == 4) {
        return;
    }
    InitAnimationForceUpdate(e, e->animationState);
}

// Init: sets the first action, the hitbox and the start height, then starts the animation.
void em1d_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 4;
    e->hitbox = em1d_hitbox;
    e->z.HALF.HI = -4;
    InitAnimationForceUpdate(e, 0);
}

// Chooses the next move for 180 frames: less than half the time it chases a player, else it wanders.
void em1d_getdir(Entity *e) {
    ProcessMovement1Reflect(e);
    e->timer = 0xb4;
    if ((Random() & 0xf) < 7) {
        e->action = 2;
        e->speed = 0x100;
        e->child = gieniGetAimPl();
        e->direction = GetFacingDirection(e, e->child);
        seqset(e, 2);
        return;
    }
    e->action = 3;
    e->subtimer = 0x2d;
    e->speed = 0x60;
    seqset(e, 0);
}

// Aimmove: counts the timer; every 8th frame turns the entity towards its target; ends the action when the timer runs out.
void em1d_aimmove(Entity *e) {
    e->timer -= 1;
    if ((u8)e->timer != 0) {
        if ((e->timer & 7) == 0) {
            TurnDirectionToward(e, GetDirectionToEntity(e, e->child));
        }
        seqset(e, 2);
    } else {
        e->action = 1;
    }
    if (ProcessMovement1Reflect(e) != 0) {
        seqset(e, 2);
    }
    UpdateAnimationSingleFrame(e);
}

// Rndmove: walks in a random direction for the sub timer, then changes the direction and animation at random.
void em1d_rndmove(Entity *e) {
    e->timer -= 1;
    if ((u8)e->timer != 0) {
        e->subtimer -= 1;
        if ((u8)e->subtimer == 0) {
            e->subtimer = 0x2d;
            e->direction = Random() & 0x1f;
            seqset(e, 0);
        }
    } else {
        e->action = 1;
    }
    if (ProcessMovement1Reflect(e) != 0) {
        seqset(e, 0);
    }
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 1) == 0) {
        return;
    }
    if ((Random() & 3) == 0) {
        return;
    }
    InitAnimationForceUpdate(e, e->animationState);
}

// em1d_possess (0x0202fe98): the enemy hangs on its player. While the player mashes keys the grab timer counts down and
// every 0x78 frames a heart is drained; when the grab ends (or the player becomes busy) the enemy is thrown off in a
// random quarter-turn direction.
void em1d_possess(Entity *e) {
    Vars_Em1dPossess *vars = VARS(Vars_Em1dPossess, e);
    s32 slot;
    s32 released;

    UpdateAnimationSingleFrame(e);
    ObjPosCopyOfs32(e->child, e, 0, (s32)(s8)((e->frame & 3) - 1) << 16);
    e->z.HALF.HI -= 4;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (e->child != playerWork[*Knife_Single_SinglePlay_GetInstance()].entity) {
            vars->grabTimer = 0;
        }
    }
    slot = e->child->type * 0x94;
    if (data_0212ceec[slot] != 0) {
        EnemyVanish(e);
        return;
    }
    if ((*(u16 *)&data_0212cee6[slot] & 1) != 0) {
        return;
    }
    if (playerKeys[e->child->type] != 0) {
        vars->grabTimer -= 1;
    }
    released = 0;
    if (e->child->action == 3 || e->child->action == 2 || data_0212ced6[e->child->type * 0x94] != 0 ||
        (*(u16 *)&data_0212cee6[e->child->type * 0x94] & 0xc80) != 0) {
        vars->grabTimer = 0;
        released = 1;
    }
    if (vars->grabTimer != 0) {
        vars->recoverTimer -= 1;
        if (vars->recoverTimer != 0) {
            return;
        }
        vars->recoverTimer = 0x78;
        AddHeart(e->child, -4);
        e->child->iframes = 0x10;
        e->child->contactFlags = 0xa4;
        return;
    }
    e->action = 3;
    e->subtimer = 0x2d;
    e->speed = 0x60;
    e->collisionMask = 0x21ff;
    e->layer |= 0xc000;
    UpdateSpriteForCollisionLayer(e);
    e->knockbackDirection = (Random() & 0x1f) ^ 0x10;
    e->direction = e->knockbackDirection;
    e->animationState = e->direction >> 4;
    if (released != 0) {
        InitAnimationForceUpdate(e, e->animationState);
        return;
    }
    e->iframes = 0xf4;
    e->knockbackDuration = 0x10;
    InitAnimationForceUpdate(e, (e->direction >> 4) + 4);
}
