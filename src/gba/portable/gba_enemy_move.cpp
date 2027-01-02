#include "engine/bg_buff.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/sine_table.h"

// C++ version of the movement of enemies and other objects in src/gba/gba_enemy.s for the portable build: looks for walls in front
// of the object, then moves it by speed and direction. Same behaviour as the assembly, not the same bytes.

// Directions have 32 steps, clockwise from up
#define DIRECTION_UP 0
#define DIRECTION_RIGHT 8
#define DIRECTION_DOWN 0x10
#define DIRECTION_LEFT 0x18
#define DIRECTION_NONE 0x80 // does not move

// Entity.wallFlags has four bits for each side of the object, at these places
#define WALL_UP 0
#define WALL_DOWN 4
#define WALL_LEFT 8
#define WALL_RIGHT 12
// and these are the bits: the middle of the side, its end to the right or below, its end to the left or above
#define WALL_MIDDLE 8
#define WALL_PLUS 4
#define WALL_MINUS 2
#define WALL_ALL 0xe

#define WALLS_X 0xee00 // the bits that stop a move in x
#define WALLS_Y 0x00ee

#define KNOCKBACK_SPEED 0x280
#define SLIDE_SPEED 0x100

// wallFlags that stop a move, by direction
const u16 wallMasksByDirection[32] = {
    0x0006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006, 0x6006, //
    0x6000, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060, 0x6060, //
    0x0060, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660, 0x0660, //
    0x0600, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606, 0x0606,
};

// Cell tests: TRUE when an object cannot be at the point (x, y) of the map, which is in a cell with this collision byte. Below 0x10
// a cell has one bit for each quarter, 0xff is all solid, the numbers between are special cells.
typedef BOOL (*CellTest)(u32 cell, int x, int y);

// Bit 3: upper left quarter, 2: upper right, 1: lower left, 0: lower right
static BOOL isQuarterSolid(u32 cell, int x, int y) {
    return (cell >> ((y & 8 ? 0 : 2) + (x & 8 ? 0 : 1))) & 1;
}

// Walking enemies: all special cells are solid, except 0x22 and 0x23.
static BOOL isSolidForWalking(u32 cell, int x, int y) {
    if (cell >= 0x10 && cell != 0xff) {
        return cell != 0x22 && cell != 0x23;
    }
    return isQuarterSolid(cell, x, y);
}

// Flying enemies: only all solid cells count.
static BOOL isSolidForFlying(u32 cell, int x, int y) {
    return cell == 0xff;
}

// Of the special cells only 0x10 to 0x1f are solid.
static BOOL isSolid(u32 cell, int x, int y) {
    if (cell >= 0x10 && cell != 0xff) {
        return cell < 0x20;
    }
    return isQuarterSolid(cell, x, y);
}

// Swimming enemies (em21): can only be in cells 0x20.
static BOOL isSolidForSwimming(u32 cell, int x, int y) {
    return cell != 0x20;
}

static inline const Hitbox *hitboxOf(const Entity *e) {
    return (const Hitbox *)e->hitbox;
}

// Centre of the hitbox in the map
static inline int getMapX(const Entity *e) {
    return (u16)e->x.HALF.HI - mapState.originX + hitboxOf(e)->offsetX;
}

static inline int getMapY(const Entity *e) {
    return (u16)e->y.HALF.HI - mapState.originY + hitboxOf(e)->offsetY;
}

// Tests a point of the map on the layer of the object. The map repeats every 64 cells.
static BOOL testPoint(const Entity *e, int x, int y, CellTest test) {
    return test(layerCollisionMaps[e->layer >> 14][(x >> 4 & 0x3f) | (y >> 4 & 0x3f) << 6], x, y);
}

// WALL_PLUS and WALL_MINUS for a side of the object with the middle (x, y), which reaches (dx, dy) to both ends
static u32 testEnds(const Entity *e, int x, int y, int dx, int dy, CellTest test) {
    return (testPoint(e, x + dx, y + dy, test) ? WALL_PLUS : 0) | (testPoint(e, x - dx, y - dy, test) ? WALL_MINUS : 0);
}

static u32 testSide(const Entity *e, int x, int y, int dx, int dy, CellTest test) {
    return (testPoint(e, x, y, test) ? WALL_MIDDLE : 0) | testEnds(e, x, y, dx, dy, test);
}

// Steps

// One step with this speed and direction (0 to 31) where the walls allow it. Returns bit 0: moved in x, bit 1: moved in y; also
// with speed 0.
static int moveStep(Entity *e, s32 speed, u8 direction, u16 wallFlags) {
    u16 blocked = wallFlags & wallMasksByDirection[direction];
    int moved = 0;

    if (!(blocked & WALLS_X)) {
        s16 sine = trigTable[direction * 8];

        if (sine != 0) {
            moved |= 1;
            e->x.WORD += fix_mul(sine, speed) << 8;
        }
    }
    if (!(blocked & WALLS_Y)) {
        s16 cosine = sinTable256[direction * 8];

        if (cosine != 0) {
            moved |= 2;
            e->y.WORD -= fix_mul(cosine, speed) << 8;
        }
    }
    return moved;
}

// One step with the speed, direction and wallFlags of the object. The assembly gets the result in r1 (LinearMoveStep_asm in the
// bridge).
int LinearMoveStep(Entity *e) {
    if (e->direction & DIRECTION_NONE) {
        return 0;
    }
    return moveStep(e, e->speed, e->direction, e->wallFlags);
}

// One step with other values than those of the object. Used by rc_yuka.
void LinearMoveWithWalls(Entity *e, s32 speed, u8 direction, u16 wallFlags) {
    moveStep(e, speed, direction, wallFlags);
}

// ProcessMovement: wallFlags from the ends of the two sides in front (left or right, above or below), then one step. The versions
// differ in the cells that stop the object.

static inline u32 findWalls(const Entity *e, CellTest test) {
    const Hitbox *box = hitboxOf(e);
    int x = getMapX(e);
    int y = getMapY(e);
    BOOL left = e->direction >= DIRECTION_DOWN;
    BOOL down = e->direction >= DIRECTION_RIGHT && e->direction < DIRECTION_LEFT;

    return testEnds(e, left ? x - box->sideHalfWidth : x + box->sideHalfWidth, y, 0, box->sideHalfHeight, test)
               << (left ? WALL_LEFT : WALL_RIGHT) |
           testEnds(e, x, down ? y + box->frontHalfHeight : y - box->frontHalfHeight, box->frontHalfWidth, 0, test)
               << (down ? WALL_DOWN : WALL_UP);
}

// Returns what LinearMoveStep returns.
static int processMovement(Entity *e, CellTest test) {
    e->wallFlags = findWalls(e, test);
    return LinearMoveStep(e);
}

// The same, then turns the direction away from the walls. Returns the walls, not what moved: 0 when there were none.
static int processMovementReflect(Entity *e, CellTest test) {
    processMovement(e, test);
    ReflectDirection(e, e->wallFlags);
    return e->wallFlags;
}

int ProcessMovement0(Entity *e) {
    return processMovement(e, isSolidForWalking);
}

int ProcessMovement0Reflect(Entity *e) {
    return processMovementReflect(e, isSolidForWalking);
}

int ProcessMovement1Reflect(Entity *e) {
    return processMovementReflect(e, isSolidForFlying);
}

int ProcessMovement2(Entity *e) {
    return processMovement(e, isSolid);
}

int ProcessMovement2Reflect(Entity *e) {
    return processMovementReflect(e, isSolid);
}

// The assembly also has a type 3 (only 0x0f to 0x1f and 0xff are solid). Nothing calls it.

void ProcessMovement4(Entity *e) {
    processMovement(e, isSolidForSwimming);
}

// LinearMove: wallFlags only from the sides that the direction points to, with their middle

// Sets wallFlags for a move in this direction. Straight up and down leave out the sides, straight left and right leave out above and
// below.
static void updateWallFlags(Entity *e, u8 direction, CellTest test) {
    const Hitbox *box = hitboxOf(e);
    int x = getMapX(e);
    int y = getMapY(e);
    u32 walls = 0;

    if ((direction & 0xf) != 0) {
        BOOL left = (direction & 0x10) != 0;

        walls = testSide(e, left ? x - box->sideHalfWidth : x + box->sideHalfWidth, y, 0, box->sideHalfHeight, test)
                << (left ? WALL_LEFT : WALL_RIGHT);
    }
    if ((direction & 0xf) != 8) {
        BOOL down = ((direction + 8) & 0x10) != 0;

        walls |= testSide(e, x, down ? y + box->frontHalfHeight : y - box->frontHalfHeight, box->frontHalfWidth, 0, test)
                 << (down ? WALL_DOWN : WALL_UP);
    }
    e->wallFlags = walls;
}

// Moves by the speed and direction of the object.
void LinearMoveUpdate(Entity *e) {
    if (!(e->direction & DIRECTION_NONE)) {
        updateWallFlags(e, e->direction, isSolid);
    }
    LinearMoveStep(e);
}

// Moves by this speed and direction (0 to 31). Used to pull and push objects.
void LinearMoveDirection(Entity *e, s32 speed, u8 direction) {
    updateWallFlags(e, direction, isSolid);
    moveStep(e, speed, direction, e->wallFlags);
}

// Direction in which an object that moves straight into a wall slides along it: to the first side where its corner and the whole
// side next to it are free. The same direction when there is no wall in front or both sides are blocked.
static u8 getSlideDirection(u8 direction, u32 walls) {
    int front;

    if (direction == DIRECTION_UP || direction == DIRECTION_DOWN) {
        front = direction == DIRECTION_UP ? WALL_UP : WALL_DOWN;
        if (walls & WALL_ALL << front) {
            if (!(walls & (WALL_ALL << WALL_RIGHT | WALL_PLUS << front))) {
                return DIRECTION_RIGHT;
            }
            if (!(walls & (WALL_ALL << WALL_LEFT | WALL_MINUS << front))) {
                return DIRECTION_LEFT;
            }
        }
    } else {
        front = direction == DIRECTION_RIGHT ? WALL_RIGHT : WALL_LEFT;
        if (walls & WALL_ALL << front) {
            if (!(walls & (WALL_ALL << WALL_UP | WALL_MINUS << front))) {
                return DIRECTION_UP;
            }
            if (!(walls & (WALL_ALL << WALL_DOWN | WALL_PLUS << front))) {
                return DIRECTION_DOWN;
            }
        }
    }
    return direction;
}

// Moves by this speed and direction with the wallFlags of the object. Straight against the corner of a wall it slides around it.
// Used for the players.
void LinearMoveSlide(Entity *e, s32 speed, u8 direction) {
    if (direction & DIRECTION_NONE) {
        return;
    }
    if ((direction & 7) == 0) {
        u8 slide = getSlideDirection(direction, e->wallFlags);

        if (slide != direction) {
            direction = slide;
            speed = SLIDE_SPEED;
        }
    }
    moveStep(e, speed, direction, e->wallFlags);
}

// Knockback

// Counts knockbackDuration to 0 from both sides. FALSE when there is no knockback.
static BOOL countKnockback(Entity *e) {
    s8 frames = e->knockbackDuration;

    if (frames == 0) {
        return FALSE;
    }
    e->knockbackDuration = frames < 0 ? frames + 1 : frames - 1;
    return TRUE;
}

// Handler of the enemies for the time of a knockback: moves along knockbackDirection.
void KnockbackMove(Entity *e) {
    if (countKnockback(e)) {
        LinearMoveDirection(e, KNOCKBACK_SPEED, e->knockbackDirection);
    }
}

// Sets wallFlags for a move of an enemy in the air, which only all solid cells stop. From gba_object.s.
// The original has a mistake here: in a diagonal direction the walls to the left or right come out one bit too low, UpdateWallFlagsDir
// has one more shift. Then a wall at the lower end of the side counts as one at the upper end, and the real upper end does not count.
void UpdateWallFlagsFlying(Entity *e, u8 direction) {
    if (direction & DIRECTION_NONE) {
        return;
    }
    updateWallFlags(e, direction, isSolidForFlying);
    if (direction & 7) {
        e->wallFlags = (e->wallFlags & 0xff) | (e->wallFlags >> 1 & 0xff00);
    }
}

// The same as KnockbackMove for enemies in the air.
void KnockbackMoveFlying(Entity *e) {
    if (countKnockback(e)) {
        u8 direction = e->knockbackDirection;

        UpdateWallFlagsFlying(e, direction);
        moveStep(e, KNOCKBACK_SPEED, direction, e->wallFlags);
    }
}
