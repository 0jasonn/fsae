#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em1a.h"

// Actor em1a (original names from the debug build): Em1a, em1a_normal, em1a_damage, em1a_init,
// em1a_revivalwait, em1a_move, em1a_move_u, em1a_move_ur, em1a_move_r, em1a_move_dr, em1a_move_d,
// em1a_move_dl, em1a_move_l, em1a_move_ul, em1a_move_wait. em1a_getNextInfo is in the next unit.

void Em1a(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        func_02084700(e);
    }
    em1a_actions[GetNextFunction(e)](e);
}

void em1a_normal(Entity *e) {
    em1a_normalActions[e->action](e);
}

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

void em1a_move(Entity *e) {
    e->z.HALF.HI = em1a_bobTable[((frameCounter.frame + e->subtimer) & 0x30) >> 4];
    UpdateAnimationSingleFrame(e);
    em1a_moveActions[e->subAction](e);
}

void em1a_move_u(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY < e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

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

void em1a_move_r(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    em1a_getNextInfo(e);
}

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

void em1a_move_d(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetY > e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = vars->targetY;
    em1a_getNextInfo(e);
}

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

void em1a_move_l(Entity *e) {
    Vars_Em1a *vars = VARS(Vars_Em1a, e);

    MoveDir(e);
    if (vars->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = vars->targetX;
    em1a_getNextInfo(e);
}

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

void em1a_move_wait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    em1a_getNextInfo(e);
}

// Actor em1a (original names from the debug build): em1a_getNextInfo (second unit; the first is em1a.cpp).

// One route entry: bit 15 of cmd selects a wait of `distance` frames, otherwise cmd holds the direction (bits 2..4 select
// the move) and `distance`/`speed` the length and speed of the leg.
typedef struct Em1aRouteEntry {
    /* 00 */ u16 cmd;
    /* 02 */ u16 distance;
    /* 04 */ u16 speed;
    /* 06 */ u16 unk_06;
} Em1aRouteEntry;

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
