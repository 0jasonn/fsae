#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em1a.h"

// Actor em1a: floats along a route read from the area's data (straight legs in eight directions and waits). When hit it
// bursts and a new one comes back at the start after a while.

void em1a_normal(Entity *e);
void em1a_damage(Entity *e);
void em1a_init(Entity *e);
void em1a_revivalwait(Entity *e);
void em1a_move(Entity *e);
void em1a_move_u(Entity *e);
void em1a_move_ur(Entity *e);
void em1a_move_r(Entity *e);
void em1a_move_dr(Entity *e);
void em1a_move_d(Entity *e);
void em1a_move_dl(Entity *e);
void em1a_move_l(Entity *e);
void em1a_move_ul(Entity *e);
void em1a_move_wait(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1a_anim0[] = {0, 12, 0, 0, 1, 12, 0, 0x80, 8, 0};
extern const u8 *const em1a_anims[] = {em1a_anim0};

// Indexed by GetNextFunction(e)
static const EntityFunc em1a_actions[] = {em1a_normal, em1a_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em1a_hitbox[] = {0, 2, 0, 0, 0, 0, 6, 6};
static const EntityFunc em1a_normalActions[] = {em1a_init, em1a_revivalwait, em1a_move}; // indexed by e->action
// Indexed by e->subAction
static const EntityFunc em1a_moveActions[] = {
    em1a_move_u, em1a_move_ur, em1a_move_r, em1a_move_dr, em1a_move_d, em1a_move_dl, em1a_move_l, em1a_move_ul,
    em1a_move_wait,
};
static const s8 em1a_bobTable[] = {-4, -5, -4, -3}; // z offset from frameCounter and subtimer

// Per-frame update: runs the handler for the enemy's condition (GetNextFunction).
void Em1a(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em1a_actions[GetNextFunction(e)](e);
}

// Normal condition: runs the handler of the current action.
void em1a_normal(Entity *e) {
    em1a_normalActions[e->action](e);
}

// Damage handler: explodes, creates a replacement at the home position that comes back after 720 frames, and removes
// itself.
void em1a_damage(Entity *e) {
    Entity *set;
    Entity *child;
    Vars_Em1a *childVars;

    set = GetSetWork(0x20, 0xff, 0);
    if (set != NULL) {
        ObjPosCopy(e, set);
    }
    child = GetEnemyWork(0x1a);
    if (child != NULL) {
        childVars = VARS(Vars_Em1a, child);
        ObjPosCopy(e, child);
        child->x.HALF.HI = VARS(Vars_Em1a, e)->homeX;
        child->y.HALF.HI = VARS(Vars_Em1a, e)->homeY;
        child->type2 = e->type2;
        childVars->revivalTimer = 0x2d0;
    }
    PutObjWork(e);
}

// Remembers the home position, reads the first leg of its route and starts either floating or waiting to come back.
void em1a_init(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    e->subtimer = Random();
    e->groundFxOffsetY = 6;
    e->hitbox = em1a_hitbox;
    vars->homeX = e->x.HALF.HI;
    vars->homeY = e->y.HALF.HI;
    vars->infoPtr = GetInfoAdrs(e->areaIndex, e->type2);
    vars->infoBase = vars->infoPtr;
    em1a_getNextInfo(e);
    InitAnimationForceUpdate(e, 0);
    if (vars->revivalTimer != 0) {
        e->action = 1;
        e->statusFlags &= 0x7f;
    } else {
        e->action = 2;
        e->spriteSettings.draw = 1;
    }
}

// Waits to come back, blinking during the last 120 frames.
void em1a_revivalwait(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    vars->revivalTimer--;
    if (vars->revivalTimer == 0) {
        e->action = 2;
        e->spriteSettings.draw = 1;
        e->statusFlags |= 0x80;
        return;
    }
    if (vars->revivalTimer < 0x78) {
        e->spriteSettings.draw ^= 1;
    }
}

// Bobs up and down, animates and runs the handler of the current leg (subAction).
void em1a_move(Entity *e) {
    e->z.HALF.HI = em1a_bobTable[((frameCounter.frame + e->subtimer) & 0x30) >> 4];
    UpdateAnimationSingleFrame(e);
    em1a_moveActions[e->subAction](e);
}

// Leg upwards: moves until the target is reached, then takes the next leg.
void em1a_move_u(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY < e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Leg up and to the right, until the target is reached.
void em1a_move_ur(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY < e->y.HALF.HI || vars->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Leg to the right, until the target is reached.
void em1a_move_r(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    em1a_getNextInfo(e);
}

// Leg down and to the right, until the target is reached.
void em1a_move_dr(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY > e->y.HALF.HI || vars->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Leg downwards, until the target is reached.
void em1a_move_d(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY > e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Leg down and to the left, until the target is reached.
void em1a_move_dl(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY > e->y.HALF.HI || vars->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Leg to the left, until the target is reached.
void em1a_move_l(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    em1a_getNextInfo(e);
}

// Leg up and to the left, until the target is reached.
void em1a_move_ul(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY < e->y.HALF.HI || vars->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

// Wait leg: stays for the given frames, then takes the next leg.
void em1a_move_wait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    em1a_getNextInfo(e);
}

// One route entry: bit 15 of cmd selects a wait of `distance` frames, otherwise cmd holds the direction (bits 2..4 select
// the move) and `distance`/`speed` the length and speed of the leg.
typedef struct Em1aRouteEntry {
    /* 00 */ u16 cmd;
    /* 02 */ u16 distance;
    /* 04 */ u16 speed;
    /* 06 */ u16 unk_06;
} Em1aRouteEntry;

// Reads the next entry of the route and starts it (a wait, or a direction with distance and speed). At the end mark
// 0xffff the route starts over.
void em1a_getNextInfo(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);
    Em1aRouteEntry *entry;
    u16 cmd;
    u8 direction;

    if (((Em1aRouteEntry *)vars->infoPtr)->cmd == 0xffff) {
        vars->infoPtr = vars->infoBase;
    }
    entry = (Em1aRouteEntry *)vars->infoPtr;
    cmd = entry->cmd;
    if (cmd & 0x8000) {
        e->subAction = 8;
        e->timer = (u8)entry->distance;
    } else {
        e->direction = (u8)cmd;
        direction = e->subAction = (cmd & 0xff) >> 2;
        switch (direction) {
        case 1:
            vars->targetX = e->x.HALF.HI + entry->distance;
        case 0:
            vars->targetY = e->y.HALF.HI - entry->distance;
            break;
        case 3:
            vars->targetY = e->y.HALF.HI + entry->distance;
        case 2:
            vars->targetX = e->x.HALF.HI + entry->distance;
            break;
        case 5:
            vars->targetX = e->x.HALF.HI - entry->distance;
        case 4:
            vars->targetY = e->y.HALF.HI + entry->distance;
            break;
        case 7:
            vars->targetY = e->y.HALF.HI - entry->distance;
        case 6:
            vars->targetX = e->x.HALF.HI - entry->distance;
            break;
        }
        if (entry->speed != 0) {
            e->speed = entry->speed;
        }
    }
    vars->infoPtr += 8;
}
