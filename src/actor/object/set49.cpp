#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"
#include "actor/object/set49.h"
#include "engine/player.h"
#include "game/frame_load.h"
#include "actor/object/frontcheck.h"

// Actor set49: finds a cell of a known kind under itself and rewrites the block of cells around it, together with the
// matching block up to 8 cells away, with the cell lists of the stage. Then it removes itself.

void set49_init(Entity *e);
void set49_move(Entity *e);

// Tiles of the cell lists: the block tiles are the 2x3 cells written to layer 0x4000 (6 for each of the 4 directions),
// the edge tiles the 3 cells written to layer 0x8000 (3 for each of the 16 types).
static const u16 set49_edgeTiles4[] = {
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x407, 0x408, 0x409, 0x433, 0x436, 0x439, 0x419, 0x41a, 0x41b, 0x423, 0x426, 0x429,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x407, 0x408, 0x409, 0x433, 0x436, 0x439, 0x419, 0x41a, 0x41b, 0x423, 0x426, 0x429,
};
static const EntityFunc set49Table[] = {set49_init, set49_move};
static const u16 set49_edgeTiles1[] = {
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
};
static const u16 set49_blockTiles3[] = {
    0x3cb, 0x3cc, 0x3cd, 0x3ce, 0x3cf, 0x3d0,
    0x3f8, 0x3f9, 0x3fa, 0x3fb, 0x3fc, 0x3fd,
    0x3d7, 0x3d8, 0x3d9, 0x3da, 0x3db, 0x3dc,
    0x3e9, 0x3ea, 0x3eb, 0x3ec, 0x3ed, 0x3ee,
};
static const u16 set49_blockTiles1[] = {
    0x404, 0x405, 0x406, 0x40a, 0x40b, 0x40c,
    0x431, 0x432, 0x434, 0x435, 0x437, 0x438,
    0x413, 0x414, 0x415, 0x416, 0x417, 0x418,
    0x422, 0x424, 0x425, 0x427, 0x428, 0x42a,
};
static const u16 set49_blockTiles4[] = {
    0x3cb, 0x3cc, 0x3cd, 0x3ce, 0x3cf, 0x3d0,
    0x3f8, 0x3f9, 0x3fa, 0x3fb, 0x3fc, 0x3fd,
    0x3d7, 0x3d8, 0x3d9, 0x3da, 0x3db, 0x3dc,
    0x3e9, 0x3ea, 0x3eb, 0x3ec, 0x3ed, 0x3ee,
};
static const u16 set49_edgeTiles2[] = {
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
};
static const u16 set49_edgeTiles0[] = {
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
};
static const u16 set49_blockTiles2[] = {
    0x3cb, 0x3cc, 0x3cd, 0x3ce, 0x3cf, 0x3d0,
    0x3f8, 0x3f9, 0x3fa, 0x3fb, 0x3fc, 0x3fd,
    0x3d7, 0x3d8, 0x3d9, 0x3da, 0x3db, 0x3dc,
    0x3e9, 0x3ea, 0x3eb, 0x3ec, 0x3ed, 0x3ee,
};
// Cell kinds searched for, indexed by type
static const u16 searchTargetTable[] = {
    0x3c6, 0x3f1, 0x3d2, 0x3e3,
    0x402, 0x42d, 0x40e, 0x41f,
    0x43e, 0x460, 0x447, 0x455,
    0x46e, 0x490, 0x477, 0x485,
    0xffff,
};
static const u16 set49_edgeTiles3[] = {
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x407, 0x408, 0x409, 0x433, 0x436, 0x439, 0x419, 0x41a, 0x41b, 0x423, 0x426, 0x429,
    0x3c8, 0x3c9, 0x3ca, 0x3f5, 0x3f6, 0x3f7, 0x3dd, 0x3de, 0x3df, 0x3e6, 0x3e7, 0x3e8,
    0x407, 0x408, 0x409, 0x433, 0x436, 0x439, 0x419, 0x41a, 0x41b, 0x423, 0x426, 0x429,
};
static const u16 set49_blockTiles0[] = {
    0x404, 0x405, 0x406, 0x40a, 0x40b, 0x40c,
    0x431, 0x432, 0x434, 0x435, 0x437, 0x438,
    0x413, 0x414, 0x415, 0x416, 0x417, 0x418,
    0x422, 0x424, 0x425, 0x427, 0x428, 0x42a,
};
// Tile lists, indexed by the frame's roomNo and 15 + roomNo
static const u16 *const set49CellListsB[] = {
    set49_blockTiles2, set49_blockTiles1, set49_blockTiles4, set49_blockTiles0, set49_blockTiles1, set49_blockTiles1,
    set49_blockTiles3, set49_blockTiles3, set49_blockTiles3, set49_blockTiles3, set49_blockTiles3, set49_blockTiles1,
    set49_blockTiles4, set49_blockTiles0, set49_blockTiles2, set49_edgeTiles2, set49_edgeTiles4, set49_edgeTiles0,
    set49_edgeTiles3, set49_edgeTiles4, set49_edgeTiles4, set49_edgeTiles1, set49_edgeTiles1, set49_edgeTiles1,
    set49_edgeTiles1, set49_edgeTiles1, set49_edgeTiles4, set49_edgeTiles0, set49_edgeTiles3, set49_edgeTiles2,
};
// Tile lists, indexed by the stage group (0-6) and 7 + group (second lists)
static const u16 *const set49CellListsA[] = {
    set49_blockTiles1, set49_blockTiles0, set49_blockTiles2, set49_blockTiles4, set49_blockTiles1, set49_blockTiles3,
    set49_blockTiles3, set49_edgeTiles4, set49_edgeTiles3, set49_edgeTiles2, set49_edgeTiles0, set49_edgeTiles4,
    set49_edgeTiles1, set49_edgeTiles1,
};

// Runs the handler of the current action.
void Set49(Entity *e) {
    set49Table[e->action](e);
}

// set49_init, 0x0206f69c: starts the action, computes the map cell and looks it up in searchTargetTable
void set49_init(Entity *e) {
    const u16 *p;
    u16 v;
    s32 key;
    u32 idx;

    e->action = 1;
    VARS(Vars_Set49, e)->cellIndex = ((e->x.HALF.HI - mapState.originX) >> 4) |
                                     (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    key = GetCellKind(VARS(Vars_Set49, e)->cellIndex, e->layer);
    p = searchTargetTable;
    v = 0x3c6;
    for (;;) {
        if (key == v) {
            idx = ((u32)p - (u32)searchTargetTable) >> 1;
            e->type = idx;
            if (e->type >= 8) {
                SoundReq(0x10);
            }
            searchCell(e);
            return;
        }
        p++;
        v = *p;
        if (v == 0xffff) {
            PutObjWork(e);
            return;
        }
    }
}

// set49_move (0x0206f750): rewrites the map cells around the object's cell (and around the cell searchCell found, when
// there is one) with the tiles of its cell lists, in the order given by its direction, then removes the object.
void set49_move(Entity *e) {
    Vars_Set49 *v = VARS(Vars_Set49, e);
    const u16 *listA;
    const u16 *listB;
    u8 room;
    int dir;

    if (gameState.stageNo >= 5) {
        dir = e->type & 3;
        room = bgmIndexTable[gameState.stageNo][gameState.floorNo].frame->roomNo;
        listA = set49CellListsB[room] + dir * 6;
        listB = set49CellListsB[room + 15] + e->type * 3;
    } else {
        dir = e->type & 3;
        listA = set49CellListsA[gameState.stageNo] + dir * 6;
        listB = set49CellListsA[gameState.stageNo + 7] + e->type * 3;
    }
    switch (dir) {
    case 0:
        RewCell(listA[0], v->cellIndex - 65, 0x4000);
        RewCell(listA[1], v->cellIndex - 64, 0x4000);
        RewCell(listA[2], v->cellIndex - 63, 0x4000);
        RewCell(listA[3], v->cellIndex - 1, 0x4000);
        RewCell(listA[4], v->cellIndex, 0x4000);
        RewCell(listA[5], v->cellIndex + 1, 0x4000);
        RewCell(listB[0], v->cellIndex - 65, 0x8000);
        RewCell(listB[1], v->cellIndex - 64, 0x8000);
        RewCell(listB[2], v->cellIndex - 63, 0x8000);
        if (v->foundCell != 0xffff) {
            RewCell(listA[12], v->foundCell - 1, 0x4000);
            RewCell(listA[13], v->foundCell, 0x4000);
            RewCell(listA[14], v->foundCell + 1, 0x4000);
            RewCell(listA[15], v->foundCell + 63, 0x4000);
            RewCell(listA[16], v->foundCell + 64, 0x4000);
            RewCell(listA[17], v->foundCell + 65, 0x4000);
            RewCell(listB[6], v->foundCell + 63, 0x8000);
            RewCell(listB[7], v->foundCell + 64, 0x8000);
            RewCell(listB[8], v->foundCell + 65, 0x8000);
        }
        break;
    case 1:
        RewCell(listA[0], v->cellIndex - 64, 0x4000);
        RewCell(listA[1], v->cellIndex - 63, 0x4000);
        RewCell(listA[2], v->cellIndex, 0x4000);
        RewCell(listA[3], v->cellIndex + 1, 0x4000);
        RewCell(listA[4], v->cellIndex + 64, 0x4000);
        RewCell(listA[5], v->cellIndex + 65, 0x4000);
        RewCell(listB[0], v->cellIndex - 63, 0x8000);
        RewCell(listB[1], v->cellIndex + 1, 0x8000);
        RewCell(listB[2], v->cellIndex + 65, 0x8000);
        if (v->foundCell != 0xffff) {
            RewCell(listA[12], v->foundCell - 65, 0x4000);
            RewCell(listA[13], v->foundCell - 64, 0x4000);
            RewCell(listA[14], v->foundCell - 1, 0x4000);
            RewCell(listA[15], v->foundCell, 0x4000);
            RewCell(listA[16], v->foundCell + 63, 0x4000);
            RewCell(listA[17], v->foundCell + 64, 0x4000);
            RewCell(listB[6], v->foundCell - 65, 0x8000);
            RewCell(listB[7], v->foundCell - 1, 0x8000);
            RewCell(listB[8], v->foundCell + 63, 0x8000);
        }
        break;
    case 2:
        RewCell(listA[0], v->cellIndex - 1, 0x4000);
        RewCell(listA[1], v->cellIndex, 0x4000);
        RewCell(listA[2], v->cellIndex + 1, 0x4000);
        RewCell(listA[3], v->cellIndex + 63, 0x4000);
        RewCell(listA[4], v->cellIndex + 64, 0x4000);
        RewCell(listA[5], v->cellIndex + 65, 0x4000);
        RewCell(listB[0], v->cellIndex + 63, 0x8000);
        RewCell(listB[1], v->cellIndex + 64, 0x8000);
        RewCell(listB[2], v->cellIndex + 65, 0x8000);
        if (v->foundCell != 0xffff) {
            RewCell(listA[-12], v->foundCell - 65, 0x4000);
            RewCell(listA[-11], v->foundCell - 64, 0x4000);
            RewCell(listA[-10], v->foundCell - 63, 0x4000);
            RewCell(listA[-9], v->foundCell - 1, 0x4000);
            RewCell(listA[-8], v->foundCell, 0x4000);
            RewCell(listA[-7], v->foundCell + 1, 0x4000);
            RewCell(listB[-6], v->foundCell - 65, 0x8000);
            RewCell(listB[-5], v->foundCell - 64, 0x8000);
            RewCell(listB[-4], v->foundCell - 63, 0x8000);
        }
        break;
    case 3:
        RewCell(listA[0], v->cellIndex - 65, 0x4000);
        RewCell(listA[1], v->cellIndex - 64, 0x4000);
        RewCell(listA[2], v->cellIndex - 1, 0x4000);
        RewCell(listA[3], v->cellIndex, 0x4000);
        RewCell(listA[4], v->cellIndex + 63, 0x4000);
        RewCell(listA[5], v->cellIndex + 64, 0x4000);
        RewCell(listB[0], v->cellIndex - 65, 0x8000);
        RewCell(listB[1], v->cellIndex - 1, 0x8000);
        RewCell(listB[2], v->cellIndex + 63, 0x8000);
        if (v->foundCell != 0xffff) {
            RewCell(listA[-12], v->foundCell - 64, 0x4000);
            RewCell(listA[-11], v->foundCell - 63, 0x4000);
            RewCell(listA[-10], v->foundCell, 0x4000);
            RewCell(listA[-9], v->foundCell + 1, 0x4000);
            RewCell(listA[-8], v->foundCell + 64, 0x4000);
            RewCell(listA[-7], v->foundCell + 65, 0x4000);
            RewCell(listB[-6], v->foundCell - 63, 0x8000);
            RewCell(listB[-5], v->foundCell + 1, 0x8000);
            RewCell(listB[-4], v->foundCell + 65, 0x8000);
        }
        break;
    }
    PutObjWork(e);
}

// Looks up to 8 cells away in the direction of type for the matching cell kind and keeps it in foundCell (0xffff:
// none).
void searchCell(Entity *e) {
    Vars_Set49 *v = VARS(Vars_Set49, e);
    u16 cell;
    v->foundCell = 0xffff;

    u16 target;
    s16 delta;
    delta = cellDeltaTable[e->type & 3];
    cell = v->cellIndex + delta;
    target = searchTargetTable[((e->type + 2) & 3) + (e->type & 0xc)];
    u16 i;
    for (i = 0; i < 8; i++, cell += delta) {
        if (target == GetCellKind(cell, e->layer)) {
            v->foundCell = cell;
            return;
        }
    }
}
