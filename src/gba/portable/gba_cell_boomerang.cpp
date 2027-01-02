#include "actor/object/boomerang.h"
#include "engine/functions.h"

// C++ version of the flight of the boomerang in src/gba/gba_cell.s (0x02083b1c to 0x02083c2a) for the portable build. Boomerang
// in gba_screen.s runs the function of the current action from boomerangStepTable: init, wait, boomerang_move,
// boomerang_return. Same behaviour as the assembly, not the same bytes.

#define HIT_KIND_BOOMERANG 2     // what hits the cell, for HitCell
#define ACT_TILE_FLY_OVER 0x47   // blocked for walking, but projectiles pass (also in arrow.cpp)

#define TURN_TIME 12       // the boomerang slows down in the last frames before it turns, and waits as long before it comes back
#define TURN_SLOWDOWN 0x10 // speed lost per frame in that time
#define RETURN_SPEED 0x1c0
#define RETURN_SPEED_STOP 0x180 // see boomerang_return
#define RETURN_ACCELERATION 8
#define CATCH_RANGE 2 // pixels in x and y

// Hits the cell in front (cut grass, for example). direction: 0 to 7.
static void hitCellAhead(Entity *e, int direction) {
    HitCellRelative(e, HIT_KIND_BOOMERANG, boomerangProbeOffsets[direction][0], boomerangProbeOffsets[direction][1]);
}

// Hits the cell in front of the flying boomerang. With type2 0 it also changes the layer on stairs first (boomerang_init sets
// type2 1 when it is thrown on layer 0x8000).
void boomerang_hitCell(Entity *e) {
    if (e->type2 == 0) {
        UpdateProjectileLayer(e);
    }
    hitCellAhead(e, e->direction >> 2);
}

// TRUE when the boomerang is in a wall.
static inline BOOL isBlocked(Entity *e) {
    return GetActTileAtEntity(e) != ACT_TILE_FLY_OVER && LookupPairValue(GetCellKindAtEntity(e), projectilePassCells) == 0 &&
           CheckPointBlocked(e, projectileMoveCheckTable, e->x.HALF.HI, e->y.HALF.HI);
}

// Action 2, the flight away from the player. It turns back when its time is over, at a wall and when it touched something, the
// last two with a sound.
void boomerang_move(Entity *e) {
    boomerang_hitCell(e);
    MoveDir(e);
    // The second hit uses animationState as the direction, but that is not the direction of the flight, and nothing seems to set it
    // for the boomerang: it stays 0, the cell above. Looks like a mistake.
    hitCellAhead(e, e->animationState >> 1);

    if (isBlocked(e)) {
        EnqueueSFX(boomerangHitSfx[0]);
    } else {
        e->timer--;
        if (e->timer < TURN_TIME) {
            e->speed -= TURN_SLOWDOWN;
        }
        if (e->timer != 0) {
            if (e->contactFlags == 0) {
                return;
            }
            EnqueueSFX(boomerangHitSfx[0]);
        }
    }

    e->action++;
    e->timer = TURN_TIME;
    e->speed = RETURN_SPEED;
    if (e->x.WORD < 0) {
        e->x.WORD = 0;
    }
    if (e->y.WORD < 0) {
        e->y.WORD = 0;
    }
}

// Action 3, the way back: waits TURN_TIME frames, then flies to the player that threw it and is removed there. It gets faster every
// frame. The speed should probably stop at RETURN_SPEED_STOP, but it starts above that and the test is for that exact value, so it
// never stops.
void boomerang_return(Entity *e) {
    Entity *thrower;

    if (e->timer != 0) {
        e->timer--;
        return;
    }
    boomerang_hitCell(e);
    if (e->speed != RETURN_SPEED_STOP) {
        e->speed += RETURN_ACCELERATION;
    }
    thrower = e->parent;
    e->direction = GetFacingDirection(e, thrower);
    MoveDir(e);
    if (CheckEntityOverlapXY(e, thrower, CATCH_RANGE, CATCH_RANGE)) {
        RemoveCheckSlot(e);
        PutObjWork(e);
    }
}
