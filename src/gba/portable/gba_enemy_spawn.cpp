#include "actor/enemy/enemy_main.h"
#include "engine/bg_buff.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "game/area_origin.h"
#include "game/autoset.h"
#include "game/randomset.h"

// C++ version of InitObjFromEntry in src/gba/gba_enemy.s for the portable build: an enemy or object from a placement entry. Same
// behaviour as the assembly, not the same bytes.
//
// An entry has four halfwords:
//   0  bits 0-8 id, 9-12 object kind, 13-15 how the position is given (PLACE_*)
//   1  low byte type2, high byte type
//   2  x, bits 12-15 the low half of the timer
//   3  y, bits 12-15 the high half of the timer

enum {
    PLACE_AT,        // 12-bit x and y in pixels
    PLACE_LIST,      // 10-bit x and y, bits 10-11 of both: number of the object list
    PLACE_RANDOM,    // a random free cell of a rectangle: bits 0-5 width and height - 1, bits 6-11 first cell
    PLACE_RANDOM_ANY, // the same, but the cell may be occupied
    PLACE_LAYER      // 10-bit x and y, bits 10-15 of x: layer
};

#define RANDOM_TRIES 8

#define KIND_ENEMY 3
#define KIND_OBJECT 6

// Is the id in the list? 0xffff ends it.
static BOOL isInList(const u16 *list, u16 id) {
    for (; *list != 0xffff; list++) {
        if (*list == id) {
            return TRUE;
        }
    }
    return FALSE;
}

// Next cell of a random set: a list in random order, its length comes first. After the last cell it starts again.
static u16 getNextCell(RandomSetWork *set) {
    u32 next = set->current + 1;
    u16 cell = set->cells[next];

    set->current = next < set->cells[0] ? next : 0;
    return cell;
}

// TRUE when the cell or its neighbour (the other one of an even and an odd cell) has collision data on this layer. The assembly reads
// two bytes at once, probably left from a map with two bytes for each cell.
static inline BOOL isPairOccupied(const BG_BUFF_ *map, u16 cell) {
    return *(const u16 *)&map->attr[cell & ~1] != 0;
}

// Sets up a new object from an entry for an area and puts it into the object list of its kind. Returns 1, or 0 when there was no cell
// for it; then the object is removed. Used by MultiEventSet, idoyukaSp and set6b_setenemy.
s32 InitObjFromEntry(Entity *e, const u16 *entry, u8 area) {
    u32 kind = entry[0] >> 9 & 0xf;
    u16 id = entry[0] & 0x1ff;
    u32 place = entry[0] >> 13;
    u16 offsetX = 0; // position of the area
    u16 offsetY = 0;
    int list = objKindListNo[kind];
    int x, y;

    e->objKind = kind;
    e->objId = id;
    if (!(kind == KIND_ENEMY && isInList(absPosEnemyIds, id)) && !(kind == KIND_OBJECT && isInList(absPosObjIds, id))) {
        offsetX = areaOrigins[area * 2];
        offsetY = areaOrigins[area * 2 + 1];
    }
    e->type = entry[1] >> 8;
    e->type2 = entry[1];

    if (place == PLACE_RANDOM || place == PLACE_RANDOM_ANY) {
        int cellX = ((entry[2] & 0xfc0) >> 2) + offsetX;
        int cellY = ((entry[3] & 0xfc0) >> 2) + offsetY;
        RandomSetWork *set = (RandomSetWork *)GetCellsInRandomSet((cellX >> 4 & 0x3f) | (cellY >> 4 & 0x3f) << 6, (entry[2] & 0x3f) + 1,
                                                                  (entry[3] & 0x3f) + 1);
        int tries = 0;
        u16 cell;

        if (set == NULL) {
            PutObjWork(e);
            return 0;
        }
        do {
            if (tries++ == RANDOM_TRIES) {
                PutObjWork(e);
                return 0;
            }
            cell = getNextCell(set);
        } while (place == PLACE_RANDOM && (isPairOccupied(&bgBuffLayer1, cell) || isPairOccupied(&bgBuffLayer2, cell)));
        x = ((cell & 0x3f) << 4) + 8;
        y = (cell >> 6 << 4) + 8;
    } else {
        u32 mask = place == PLACE_AT ? 0xfff : 0x3ff;

        x = (entry[2] & mask) + offsetX;
        y = (entry[3] & mask) + offsetY;
        if (place == PLACE_LAYER) {
            e->layer |= entry[2] >> 10 << 14 | mapState.spawnLayer;
        }
    }
    e->x.HALF.HI = x + mapState.originX;
    e->y.HALF.HI = y + mapState.originY;
    e->timer = entry[2] >> 12 | entry[3] >> 12 << 4;

    if (e->layer >> 14 == 0) {
        ResolveCollisionLayer(e);
    }
    if (place == PLACE_LIST) {
        // The list number of the entry, (entry[3] & 0xc00) >> 8 | (entry[2] & 0xc00) >> 10, should be used here. The assembly reads it
        // but then passes the object as the number, which cannot work. So no entry can use this.
        list = (int)e;
    }
    RegistObjWork(list, e);
    return 1;
}
