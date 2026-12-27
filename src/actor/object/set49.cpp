#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"
#include "actor/object/set49.h"
#include "engine/player.h"
#include "game/frame_load.h"
#include "actor/object/frontcheck.h"

// Actor set49: finds a cell of a known kind under itself and rewrites the block of cells around it, together with the
// matching block up to 8 cells away, with the cell lists of the stage. Then it removes itself.

// Action table of Set49, set49Table
extern const EntityFunc set49Table[];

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
