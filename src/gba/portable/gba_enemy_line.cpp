#include "engine/bg_buff.h"
#include "engine/frame_counter.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/player.h"
#include "game/map.h"

// C++ version of the target checks in src/gba/gba_enemy.s for the portable build: does an enemy see a player in a straight line or
// near it, and in which direction. Same behaviour as the assembly, not the same bytes.

#define PLAYER_HIDDEN 0x1000 // playerKeysPrev: enemies do not see the player

// Distances from b to a. Coordinates are unsigned here: the sign of a position does not matter.
static inline s32 distanceX(const Entity *a, const Entity *b) {
    return (u16)a->x.HALF.HI - (u16)b->x.HALF.HI;
}

static inline s32 distanceY(const Entity *a, const Entity *b) {
    return (u16)a->y.HALF.HI - (u16)b->y.HALF.HI;
}

// TRUE when a distance is from -reach to reach
static inline BOOL isWithin(s32 distance, s32 reach) {
    return (u32)(distance + reach) < (u32)(reach * 2 + 1);
}

// Number of the player that is checked in this frame: one each frame, to save time
static inline int getFramePlayer(void) {
    return frameCounter.frame & 3;
}

// The player that is checked in this frame, NULL when it does not take part. Used by em1e after CheckPlayerInLine.
Entity *GetFramePlayerEntity(void) {
    return playerWork[getFramePlayer()].entity;
}

// Line checks

enum { SIDE_UP, SIDE_RIGHT, SIDE_DOWN, SIDE_LEFT };

#define IN_LINE 0x80 // the result is IN_LINE | direction, 0 when the target is not seen

// Collision bytes below 0x10 have one bit for each quarter of the cell. The masks for a half of the cell also have the high bits, so
// that the special cells from 0x10 on are solid as a whole.
#define QUARTERS_LEFT 0xfa
#define QUARTERS_RIGHT 0xf5
#define QUARTERS_UPPER 0xfc
#define QUARTERS_LOWER 0xf3

// IN_LINE | direction when no wall is between an object and a target on the given side. The line starts 6 pixels in front of
// the object, on the other axis it is in the middle between the two. shot: the line of an arrow, which only the cells 0xff and
// 0x0f to 0x1f stop.
static u8 checkLine(const Entity *e, const Entity *target, const u8 *map, int side, BOOL shot) {
    BOOL vertical = side == SIDE_UP || side == SIDE_DOWN;
    BOOL forward = side == SIDE_RIGHT || side == SIDE_DOWN;
    s32 ex = (u16)e->x.HALF.HI;
    s32 ey = (u16)e->y.HALF.HI;
    s32 tx = (u16)target->x.HALF.HI;
    s32 ty = (u16)target->y.HALF.HI;
    s32 start = vertical ? ey : ex;
    s32 distance = vertical ? ty : tx;
    u32 x, y;
    u32 quarters, lastQuarters;
    s32 step, count;

    if (forward) {
        start += 6;
        distance -= start;
    } else {
        start -= 6;
        if (start < 0) {
            start = 0;
        }
        distance = start - distance;
    }
    if (distance < 0) {
        return 0; // closer than 6 pixels
    }
    count = (distance + 8) >> 4; // cells before the one of the target

    // The cell of the start. Not limited to the map: left of or above it this reads other memory, as the assembly does.
    x = (vertical ? (ex + tx) >> 1 : start) - mapState.originX;
    y = (vertical ? start : (ey + ty) >> 1) - mapState.originY;
    map += (x >> 4) + (y >> 4 << 6);

    step = vertical ? 64 : 1;
    if (!forward) {
        step = -step;
    }
    if (shot) {
        if (count != 0) { // a target close to the start is always seen, without a look at its cell
            for (; count >= 0; count--) {
                u8 cell = *map;

                if (cell == 0xff || (cell >= 0x0f && cell < 0x20)) {
                    return 0;
                }
                map += step;
            }
        }
    } else {
        // Only the half of the cells that the line goes through counts, in the last cell only the quarter in front of the target.
        if (vertical) {
            quarters = x & 8 ? QUARTERS_RIGHT : QUARTERS_LEFT;
            lastQuarters = forward ? QUARTERS_UPPER : QUARTERS_LOWER;
        } else {
            quarters = y & 8 ? QUARTERS_LOWER : QUARTERS_UPPER;
            lastQuarters = forward ? QUARTERS_LEFT : QUARTERS_RIGHT;
        }
        for (; count > 0; count--) {
            if (*map & quarters) {
                return 0;
            }
            map += step;
        }
        if (*map & quarters & lastQuarters) {
            return 0;
        }
    }
    return IN_LINE | side * 8;
}

// Finds the side of the object on which the target is, at most width pixels away from the straight line, and checks the line.
static u8 checkTarget(const Entity *e, s32 width, const Entity *target, BOOL shot) {
    u32 layers;
    int side;

    if (target == NULL || target->health == 0) {
        return 0;
    }
    layers = (e->layer & target->layer) >> 14;
    if (layers == 0) {
        return 0;
    }
    if (isWithin(distanceX(e, target), width)) {
        side = distanceY(e, target) >= 0 ? SIDE_UP : SIDE_DOWN;
    } else if (isWithin(distanceY(e, target), width)) {
        side = distanceX(e, target) >= 0 ? SIDE_LEFT : SIDE_RIGHT;
    } else {
        return 0;
    }
    return checkLine(e, target, layerCollisionMaps[layers], side, shot);
}

// Does the enemy see the target? IN_LINE | direction, or 0.
u8 CheckTargetInLine(Entity *e, int width, Entity *target) {
    return checkTarget(e, width, target, FALSE);
}

// Could the enemy hit the target with an arrow? Used by em25 (em24.cpp).
int CheckTargetInShotLine(Entity *e, int width, Entity *target) {
    return checkTarget(e, width, target, TRUE);
}

// CheckTargetInLine for the player of this frame.
u8 CheckPlayerInLine(Entity *e, int width) {
    if (playerKeysPrev[getFramePlayer()] & PLAYER_HIDDEN) {
        return 0;
    }
    return checkTarget(e, width, GetFramePlayerEntity(), FALSE);
}

// Targets near the enemy

// The player of this frame when it is alive, visible, on the same layer and at most width and height pixels away, else NULL. A
// width or height of 0 means any distance.
Entity *FindTargetInRange(Entity *e, int width, int height) {
    Entity *player = GetFramePlayerEntity();

    if (player != NULL && player->health != 0 && !(playerKeysPrev[player->type] & PLAYER_HIDDEN) &&
        CheckEntityOverlap(e, player, width, height)) {
        return player;
    }
    return NULL;
}

// Direction to a player. It stays the direction of the enemy when the player is dead, hidden, on another layer or at most 8 pixels
// away.
u8 GetDirectionToEntity(Entity *e, Entity *player) {
    if ((playerKeysPrev[player->type] & PLAYER_HIDDEN) || player->health == 0 || ((e->layer & player->layer) >> 14) == 0 ||
        (isWithin(distanceX(e, player), 8) && isWithin(distanceY(e, player), 8))) {
        return e->direction;
    }
    return GetFacingDirection(e, player);
}

// 1 when a hit of this kind (0 to 15, see HitCell) changes the cell. Used by em20, which does not brake in front of such a cell.
int CanHitCell(u16 cell, u16 layer, s32 hitKind) {
    u16 kind = GetCellKind(cell, layer);
    const u16 *pair;

    for (pair = hitCellKinds; pair[0] != 0; pair += 2) {
        if (pair[0] == kind) {
            return (hitCellTable[pair[1]].hitKinds >> hitKind) & 1;
        }
    }
    return 0;
}
