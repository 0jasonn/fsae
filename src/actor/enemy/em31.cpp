#include "engine/functions.h"
#include "actor/enemy/em29.h"
#include "global.h"

// Actor em31: moves along a script (honyaMove) and drops an item when it is hit.

void em31_init(Entity *e);
void em31_move(Entity *e);
void em31_normal(Entity *e);
void em31_damage(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em31_anim0[] = {
    0, 4, 0, 0, 1, 2, 0, 0, 2, 4, 0, 0, 3, 2, 0, 0, 4, 4, 0, 0, 5, 2, 0, 0,
    6, 4, 0, 0, 7, 2, 0, 0, 8, 4, 0, 0, 9, 2, 0, 0, 10, 4, 0, 0, 11, 2, 0, 0,
    12, 4, 0, 0, 13, 5, 0, 0, 14, 6, 0, 0x80, 0x3c, 0,
};

static const u8 em31_hitbox[] = {0, 0, 0, 0, 0, 0, 4, 4};
static const EntityFunc em31_stateTable[] = {em31_init, em31_move};
static const u16 em31_speeds[] = {256, 320, 384, 448};
static const u8 em31_randomFx[] = {6, 6, 8, 6, 8, 9, 6, 6, 8, 9, 6, 6, 8, 8, 9, 6};
static const u8 em31_typeFx[] = {1, 2, 3};
static const EntityFunc em31_handlerTable[] = {
    em31_normal, em31_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};

extern const u8 *const em31_anims[] = {em31_anim0};

// Per-frame update of em31: runs the handler for the enemy's condition.
void Enemy_RunHandlerTable(Entity *e) {
    EnemyFunctionHandler(e, em31_handlerTable);
}

// Normal condition of em31: runs the current action.
void em31_normal(Entity *e) {
    em31_stateTable[e->action](e);
}

// FAKE MATCH: Random takes no argument, but these call sites only match when a value is in r0 at the call.
// Revisit once the real source shape is known (see docs/nonmatching/fake_random_arg.md).
#define RANDOM_WITH_ARG(x) (((u32 (*)(u32))Random)((u32)(x)))

// Hit handler of em31: flies off the way it was knocked and drops an item behind it (by type, random for type 0); a
// kind 0 touch only turns it a little. Then the shared knockback.
void em31_damage(Entity *e) {
    u8 contact = e->contactFlags;
    u8 offset = contact - 0x84;
    if (offset <= 0x9e) {
        e->direction = e->knockbackDirection;
        if (e->knockbackDirection & 0xf) {
            SPRITE_BIT2(e)->bit2 = ((e->knockbackDirection >> 4) ^ 1) & 1;
        }
        e->speed = 0x480;
        u8 value;
        if (e->type != 0) {
            value = em31_typeFx[e->type - 1];
        } else {
            value = em31_randomFx[RANDOM_WITH_ARG(e->speed) & 0xf];
        }
        Entity *fx = GetSetWork(0, value, 1);
        if (fx != NULL) {
            fx->direction = (e->direction ^ 0x10) | 0x80;
            ObjPosCopy(e, fx);
        }
    } else if (contact == 0x80) {
        int step = (RANDOM_WITH_ARG(offset) & 1) ? 2 : -2;
        u8 turned = e->direction + (u8)step;
        e->direction = turned & 0x1f;
    }
    GenericKnockback(e, em31_handlerTable);
}

// em31_init, 0x020432dc. Sets up a fresh entity; type 0 keeps sprite bit 0 only. A direction of 0xff is replaced by a
// random heading towards a point near the scroll origin, a zero speed takes a random one from a table, then the
// script starts and the sprite bit 2 follows the direction.
void em31_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 4;
    e->z.HALF.HI = -2;
    e->hitbox = em31_hitbox;
    if (e->type != 0) {
        e->spriteSettings.shadowType = 1;
    }
    if (e->direction == 0xff) {
        u32 first = Random();
        u32 second = Random();
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, (first & 0x1f) + 0x1d8, (second & 0x1f) + 0x1e8);
    }
    if (e->speed == 0) {
        e->speed = em31_speeds[Random() & 3];
    }
    Enemy_StartScript(e);
    if (e->direction & 0xf) {
        SPRITE_BIT2(e)->bit2 = (e->direction >> 4) ^ 1;
    }
    InitAnimationForceUpdate(e, 0);
}

// Animates and moves by its script (honyaMove); removed when it leaves the box 0x168-0x287 by 0x190-0x25f.
void em31_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    honyaMove(e);
    if ((u16)(e->x.HALF.HI - 0x168) < 0x120) {
        if ((u16)(e->y.HALF.HI - 0x190) < 0xd0) {
            return;
        }
    }
    PutObjWork(e);
}
