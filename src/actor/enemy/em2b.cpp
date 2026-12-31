#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em0b_init.h"
#include "engine/entity.h"
#include "engine/data_0212c540.h"

// Actor em2b: travels for ever along a route from the area's data, like em1a but with no hit handling of its own.

typedef struct Vars_PathMover {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ const u16 *pathCursor; // current path command
    /* 74 */ const u16 *pathStart; // path start
    /* 78 */ u16 targetX; // target x
    /* 7a */ u16 targetY; // target y
    /* 7c */ s16 startX; // start x
    /* 7e */ s16 startY; // start y
} Vars_PathMover;
#define V(e) VARS(Vars_PathMover, e)

void em2b_move_u(Entity *e);
void em2b_move_ur(Entity *e);
void em2b_move_r(Entity *e);
void em2b_move_dr(Entity *e);
void em2b_move_d(Entity *e);
void em2b_move_dl(Entity *e);
void em2b_move_l(Entity *e);
void em2b_move_ul(Entity *e);
void em2b_move_wait(Entity *e);
void em2b_init(Entity *e);
void em2b_move(Entity *e);

static const EntityFunc em2b_moveActions[] = {
    em2b_move_u, em2b_move_ur, em2b_move_r, em2b_move_dr, em2b_move_d, em2b_move_dl, em2b_move_l, em2b_move_ul,
    em2b_move_wait,
};
static const EntityFunc em2b_actions[] = {em2b_init, em2b_move};

// Per-frame update: runs the handler of the current action.
void Em2b(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em2b_actions[e->action](e);
}

// Reads the route and starts its first leg.
void em2b_init(Entity *e) {
    e->subtimer = Random();
    e->groundFxOffsetY = 6;
    e->hitbox = em0b_hitbox;
    V(e)->startX = e->x.HALF.HI;
    V(e)->startY = e->y.HALF.HI;
    V(e)->pathStart = V(e)->pathCursor = (const u16 *)GetInfoAdrs(e->areaIndex, e->type2);
    em2b_getNextInfo(e);
    InitAnimationForceUpdate(e, 0);
    e->action = 1;
    e->spriteSettings.draw = 1;
}

// Runs the handler of the current leg (subAction).
void em2b_move(Entity *e) {
    em2b_moveActions[e->subAction](e);
}

// Leg upwards: moves until the target is reached, then takes the next leg.
void em2b_move_u(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY < e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Leg up and to the right, until the target is reached.
void em2b_move_ur(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY < e->y.HALF.HI) {
        return;
    }
    if (V(e)->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Leg to the right, until the target is reached.
void em2b_move_r(Entity *e) {
    MoveDir(e);
    if (V(e)->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    em2b_getNextInfo(e);
}

// Leg down and to the right, until the target is reached.
void em2b_move_dr(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY > e->y.HALF.HI || V(e)->targetX > e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Leg downwards, until the target is reached.
void em2b_move_d(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY > e->y.HALF.HI) {
        return;
    }
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Leg down and to the left, until the target is reached.
void em2b_move_dl(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY > e->y.HALF.HI) {
        return;
    }
    if (V(e)->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Leg to the left, until the target is reached.
void em2b_move_l(Entity *e) {
    MoveDir(e);
    if (V(e)->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    em2b_getNextInfo(e);
}

// Leg up and to the left, until the target is reached.
void em2b_move_ul(Entity *e) {
    MoveDir(e);
    if (V(e)->targetY < e->y.HALF.HI || V(e)->targetX < e->x.HALF.HI) {
        return;
    }
    e->x.HALF.HI = V(e)->targetX;
    e->y.HALF.HI = V(e)->targetY;
    em2b_getNextInfo(e);
}

// Wait leg: stays for the given frames, then takes the next leg.
void em2b_move_wait(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    em2b_getNextInfo(e);
}

// Reads the next entry of the route and starts it (a wait, or a direction with distance and speed). At the end mark
// 0xffff the route starts over.
void em2b_getNextInfo(Entity *e) {
    if (V(e)->pathCursor[0] == 0xffff) {
        V(e)->pathCursor = V(e)->pathStart;
    }
    const u16 *cmd = V(e)->pathCursor;
    u16 opcode = cmd[0];
    if (opcode & 0x8000) {
        e->subAction = 8;
        e->timer = cmd[1];
    } else {
        e->direction = opcode;
        e->subAction = (opcode & 0xff) >> 2;
        switch (e->subAction) {
            case 1:
                V(e)->targetX = e->x.HALF.HI + cmd[1];
            case 0:
                V(e)->targetY = e->y.HALF.HI - cmd[1];
                break;
            case 3:
                V(e)->targetY = e->y.HALF.HI + cmd[1];
            case 2:
                V(e)->targetX = e->x.HALF.HI + cmd[1];
                break;
            case 5:
                V(e)->targetX = e->x.HALF.HI - cmd[1];
            case 4:
                V(e)->targetY = e->y.HALF.HI + cmd[1];
                break;
            case 7:
                V(e)->targetY = e->y.HALF.HI - cmd[1];
            case 6:
                V(e)->targetX = e->x.HALF.HI - cmd[1];
                break;
        }
        if (cmd[2] != 0) {
            e->speed = cmd[2];
        }
    }
    V(e)->pathCursor += 4;
}
