#include "actor/object/set0f.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/sine_table.h"
#include "game/map.h"

// C++ version of the tests of src/gba/gba_object.s for the portable build: do two objects overlap, does one look at the other, is an
// object on the screen or in a wall, what does the ground do to it, and the directions between two points. Same behaviour as the
// assembly, not the same bytes.

#define LAYER_GROUP 0xc000 // the bits of Entity.layer that are compared and that select the map

static inline const Hitbox *hitboxOf(const Entity *e) {
    return (const Hitbox *)e->hitbox;
}

// Directions
// Directions have 32 steps, clockwise from up.

// Direction by octant (row) and step from the axis to the diagonal (column)
static const u8 directionToTable[8][8] = {
    {0x00, 0x01, 0x02, 0x03, 0x04}, // right of up
    {0x08, 0x07, 0x06, 0x05, 0x04}, // above right
    {0x10, 0x0f, 0x0e, 0x0d, 0x0c}, // right of down
    {0x08, 0x09, 0x0a, 0x0b, 0x0c}, // below right
    {0x00, 0x1f, 0x1e, 0x1d, 0x1c}, // left of up
    {0x18, 0x19, 0x1a, 0x1b, 0x1c}, // above left
    {0x10, 0x11, 0x12, 0x13, 0x14}, // left of down
    {0x18, 0x17, 0x16, 0x15, 0x14}, // below left
};

// The side (animationState / 2: up, right, down, left) that a direction belongs to. A diagonal belongs to none.
static const u8 sideOfDirection[32] = {
    0, 0, 0, 0, 0xff, 1, 1, 1, 1, 1, 1, 1, 0xff, 2, 2, 2, //
    2, 2, 2, 2, 0xff, 3, 3, 3, 3, 3, 3, 3, 0xff, 0, 0, 0,
};

// Sign of a coordinate that may come without it from a 16-bit load. A value that is above 0xffff already becomes a negative one,
// that can only happen next to the left or upper edge of the world (-1 plus the offset of a hitbox, for example).
static inline s32 extendSign(s32 value) {
    return value & 0xffff8000 ? value | 0xffff8000 : value;
}

// Direction from a point to another. The same point gives 4.
static u8 getDirection(s32 x, s32 y, s32 targetX, s32 targetY) {
    s32 dx = extendSign(targetX) - extendSign(x);
    s32 dy = extendSign(y) - extendSign(targetY);
    int octant = 0;
    int step;
    s32 shorter, longer, limit;

    if (dx < 0) {
        dx = -dx;
        octant = 4;
    }
    if (dy < 0) {
        dy = -dy;
        octant |= 2;
    }
    shorter = dx;
    longer = dy;
    if (dx >= dy) {
        shorter = dy;
        longer = dx;
        octant |= 1;
    }
    // The limits between the steps are 1/8, 3/8, 5/8 and 7/8.
    shorter *= 8;
    limit = longer;
    for (step = 0; step < 4 && shorter >= limit; step++) {
        limit += longer * 2;
    }
    return directionToTable[octant][step];
}

u8 CalculateDirectionTo(s16 x, s16 y, s16 targetX, s16 targetY) {
    return getDirection(x, y, targetX, targetY);
}

u8 CalculateDirectionToEntity(Entity *from, Entity *to) {
    return getDirection(from->x.HALF.HI, from->y.HALF.HI, to->x.HALF.HI, to->y.HALF.HI);
}

// Overlap tests

// TRUE when a distance is from -reach to reach. A reach of 0 always fits.
static BOOL isWithin(s32 distance, s32 reach) {
    return reach == 0 || (u32)(distance + reach) <= (u32)(reach * 2);
}

static BOOL isSameLayer(const Entity *a, const Entity *b) {
    return (a->layer & b->layer & LAYER_GROUP) != 0;
}

// TRUE when two objects are at most w and h pixels away from each other, on any layer. 0 leaves out that axis.
BOOL CheckEntityOverlapXY(Entity *a, Entity *b, s32 w, s32 h) {
    return isWithin((u16)a->x.HALF.HI - (u16)b->x.HALF.HI, w) && isWithin((u16)a->y.HALF.HI - (u16)b->y.HALF.HI, h);
}

// The same on one layer. Used by set3d, tama0f, wanwan, ObjNearPlCheck and the assembly of the players (TestEntityOverlap).
int CheckEntityOverlap(Entity *a, Entity *b, s32 w, s32 h) {
    return isSameLayer(a, b) && CheckEntityOverlapXY(a, b, w, h);
}

static BOOL isFacing(const Entity *e, u8 direction) {
    return sideOfDirection[direction] == e->animationState >> 1;
}

// CheckEntityOverlap, and a looks at b. Used by tama0f: the raised shield of a player catches the projectile; and by the players for
// what is in front of them (TestOverlapFacing).
int CheckOverlapFacing(Entity *a, Entity *b, s32 w, s32 h) {
    return CheckEntityOverlap(a, b, w, h) && isFacing(a, CalculateDirectionToEntity(a, b));
}

// TRUE when the position of a is in the hitbox of b, grown by (reachX, reachY), on the same layer, and a looks at the centre of that
// hitbox. Used by the players for the objects they can lift and hold (TestHitboxOverlapFacing).
BOOL CheckHitboxOverlapFacing(Entity *a, Entity *b, int reachX, int reachY) {
    const Hitbox *box = hitboxOf(b);
    int centerX = (u16)b->x.HALF.HI + (b->spriteSettings.flipX ? -box->offsetX : box->offsetX);
    int centerY = (u16)b->y.HALF.HI + box->offsetY;

    return isSameLayer(a, b) && isWithin((u16)a->x.HALF.HI - centerX, reachX + box->halfWidth) &&
           isWithin((u16)a->y.HALF.HI - centerY, reachY + box->halfHeight) &&
           isFacing(a, getDirection(a->x.HALF.HI, a->y.HALF.HI, centerX, centerY));
}

// Screen

#define SCREEN_BORDER 0x40 // pixels around the view that still count

// 1 when the object is in the view or near it, with its height. Used by DrawEntity, SoundReqClipped and set5c_block.
int CheckPosOnScreen(Entity *e) {
    u32 y = (u16)e->y.HALF.HI - (u16)mapState.scrollY + SCREEN_BORDER;

    return (u32)((u16)e->x.HALF.HI - (u16)mapState.scrollX + SCREEN_BORDER) < 0x181 && y < 0x121 && y + e->z.HALF.HI < 0x121;
}

// Walls

// Solid parts of the special collision values from 0x10 on, for CheckPointBlocked: one bit for each of the 4 x 4 parts of a cell,
// from the upper left one. Higher values than 0x26 would read what follows the tables, the cell data of the game (cellAttrTable, entry
// 0x27f of zeldat.bin) has none.

// Arrow, beam and boomerang
extern const u16 projectileMoveCheckTable[] = {
    0xfec8, 0xf731, 0x8cef, 0x137f, 0xffff, 0xffff, 0xffff, 0, // 0x10
    0,      0,      0,      0,      0,      0xffff, 0x3333, 0xcccc, //
    0,      0,      0,      0,      0,      0,      0xffff, // 0x20
};

// Pot and set3e. The last two values stood in front of the next table in the original.
extern const u16 pot_moveCheckTable[] = {
    0xfec8, 0xf731, 0x8cef, 0x137f, 0xffff, 0xffff, 0xffff, 0, // 0x10
    0xffff, 0,      0,      0,      0,      0xffff, 0x3333, 0xcccc, //
    0,      0,      0,      0,      0,      0,      0xffff, // 0x20
};

// 1 when the point (x, y) of the map is solid on the layer of the object, by the collision byte of its cell: below 0x10 one bit for
// each quarter, 0xff all solid, the values between by table. The position is not taken relative to the origin of the map, unlike in
// the other lookups. Used by the arrow, the beam, the boomerang, the pot and set3e.
int CheckPointBlocked(Entity *e, const u16 *table, u16 x, u16 y) {
    u32 cell = GetCollisionData((x >> 4 & 0x3f) | (y >> 4 & 0x3f) << 6, e->layer);

    if (cell >= 0x10) {
        if (cell == 0xff) {
            return 1;
        }
        return table[cell - 0x10] >> ((x >> 2 & 3) + (y >> 2 & 3) * 4) & 1;
    }
    return cell >> ((y & 8 ? 0 : 2) + (x & 8 ? 0 : 1)) & 1;
}

// Cells

// Puts an object in the middle of its cell. Used by the players.
void SnapToCellCenter(Entity *e) {
    e->x.HALF.HI = (e->x.HALF.HI & ~0xf) | 8;
    e->y.HALF.HI = (e->y.HALF.HI & ~0xf) | 8;
}

#define CELL_COUNT 0x1000

// Index of the cell of an object. Used by GetEntityCellAndFacing in the bridge.
u32 GetEntityCell(Entity *e) {
    return (((u16)e->x.HALF.HI - mapState.originX) >> 4 & 0x3f) | (((u16)e->y.HALF.HI - mapState.originY) >> 4 & 0x3f) << 6;
}

// Moves a cell index by one cell to the side facing (0 up, 2 right, 4 down, 6 left; the numbers between are diagonals) and returns the
// kind of the new cell. To the left and right of the map it goes on in the row above or below. Used by the magnetic glove and the
// ledge jump (GetCellKindAhead_asm and GetEntityCellAndFacing in the bridge). The original returns a kind from 0x4000 on with bit 15
// of the screen entry, here it is always cleared. The only caller that uses the kind compares it with 0x10f.
u16 GetCellKindAhead(Entity *e, u32 facing, u32 *cell) {
    u32 index = *cell;

    if (facing & 3) {
        index += facing & 4 ? -1 : 1;
    }
    if ((facing & 3) != 2) {
        index += (facing + 1) & 4 ? 0x40 : -0x40;
    }
    index &= CELL_COUNT - 1;
    *cell = index;
    return GetCellKind(index, e->layer);
}

// Ground

static void setLayer(Entity *e, u32 layer, u32 priority) {
    e->layer = (e->layer & ~LAYER_GROUP) | layer;
    e->spriteSettings.oamPriority = priority;
    e->spriteSettings.drawList = priority;
}

// Act tiles that change the layer of a flying object
#define ACT_TILE_LOWER 2
#define ACT_TILE_UPPER 3
#define ACT_TILE_BOTH 0x48 // and the next one

// Puts an object on the lower layer. Used by the players.
void gba_L_020861ac(Entity *e) {
    setLayer(e, 0x4000, 2);
}

// Changes the layer of a flying object by the act tile below it. Used by the arrow, the beam, throw, the boomerang and the players.
void UpdateProjectileLayer(Entity *e) {
    int tile = GetActTileAtEntity(e);

    if (tile == ACT_TILE_UPPER) {
        setLayer(e, 0x8000, 1);
    } else if (tile == ACT_TILE_LOWER) {
        gba_L_020861ac(e);
    } else if (tile == ACT_TILE_BOTH || tile == ACT_TILE_BOTH + 1) {
        setLayer(e, 0xc000, 1);
    }
}

// Hazards

enum { HAZARD_NONE, HAZARD_PIT, HAZARD_WATER, HAZARD_LAVA };

typedef struct ActTilePair {
    u16 tile; // 0: end
    u16 value;
} ActTilePair;

// Act tiles that change the layer. The value at the end is for act tile 2.
static const ActTilePair layerTiles[] = {{3, 0x8000}, {0x49, 0xc000}, {0x48, 0xc000}, {0, 0x4000}};

static const ActTilePair hazardTiles[] = {{0x43, HAZARD_PIT}, {0x21, HAZARD_LAVA}, {0, HAZARD_NONE}};

static const ActTilePair *findTile(const ActTilePair *pair, u32 tile) {
    while (pair->tile != 0 && pair->tile != tile) {
        pair++;
    }
    return pair;
}

// What the ground under the centre of the hitbox does to an object, one of HAZARD_*. Nothing while the object is not set up (action 0)
// or in the air. Also changes the layer of the object by the act tile.
int GetTileHazardType(Entity *e) {
    u32 tile;

    if (e->action == 0) {
        return HAZARD_NONE;
    }
    tile = GetCellKindRelativeToEntity(e, hitboxOf(e)->offsetX, hitboxOf(e)->offsetY);
    if (tile < 0x4000) { // otherwise the cell kind is its own act tile
        const ActTilePair *pair;

        tile = data_02171e10[tile];
        if (tile == 0) {
            return HAZARD_NONE;
        }
        pair = findTile(layerTiles, tile);
        if (pair->tile != 0) {
            setLayer(e, pair->value, 1);
        } else if (tile == ACT_TILE_LOWER) {
            setLayer(e, pair->value, 2);
        }
    }
    if (e->z.HALF.HI != 0) {
        return HAZARD_NONE;
    }
    if (tile - 0x14 < 0xd) { // the act tiles 0x14 to 0x20
        return HAZARD_WATER;
    }
    return findTile(hazardTiles, tile)->value;
}

// Types of set0f for an object that falls into something
#define FALL_PIT 0
#define FALL_WATER 0xb
#define FALL_LAVA 0xc

// Removes an object and leaves an effect at the centre of its hitbox. The effect of an enemy takes over its place in the list of the
// spawner.
static void fallInto(Entity *e, int type) {
    Entity *effect = GetSetWork(0xf, type, 0);

    if (effect != NULL) {
        effect->x.HALF.HI = e->x.HALF.HI + hitboxOf(e)->offsetX;
        effect->y.HALF.HI = e->y.HALF.HI + hitboxOf(e)->offsetY;
        effect->z.HALF.HI = e->z.HALF.HI;
        if (e->objKind == 3) {
            Entity *spawner = e->linkedEntity;

            effect->type2 = 1;
            if (spawner != NULL) {
                e->linkedEntity = NULL;
                VARS(Vars_Set0f, effect)->spawner = spawner;
                if (e->spawnSlot != 0) {
                    VARS(Vars_Set0f, effect)->spawnSlot = e->spawnSlot;
                    e->spawnSlot = 0;
                }
            }
        }
    }
    PutObjWork(e);
}

void func_02085bc4(Entity *e) {
    fallInto(e, FALL_WATER);
}

void gba_L_02085bc8(Entity *e) {
    fallInto(e, FALL_LAVA);
}

void gba_L_02085bcc(Entity *e) {
    fallInto(e, FALL_PIT);
}

static const EntityFunc tileHazardFuncs[] = {gba_L_02085bcc, func_02085bc4, gba_L_02085bc8}; // by HAZARD_* - 1

// Lets an object fall into the hazard below it. Returns 1 when that happened; the object is gone then. Used by objects, and by the
// assembly of set00, which tests the zero flag (HandleTileHazard_asm in the bridge).
int HandleTileHazard(Entity *e) {
    int hazard = GetTileHazardType(e);

    if (hazard == HAZARD_NONE) {
        return 0;
    }
    tileHazardFuncs[hazard - 1](e);
    return 1;
}
