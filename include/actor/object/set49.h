#ifndef ACTOR_OBJECT_SET49_H
#define ACTOR_OBJECT_SET49_H

#include "engine/functions.h"

// Actor fields of set49 (the searching object that looks for a cell kind around its map cell), file-local overlay.
typedef struct Vars_Set49 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 cellIndex; // map cell computed from the position
    /* 7e */ u16 foundCell; // cell found by searchCell, 0xffff when there is none
} Vars_Set49;

extern const u16 searchTargetTable[]; // cell kinds searched for, indexed by type
extern const u16 *const set49CellListsA[]; // tile lists, indexed by the stage group (0-6) and 7 + group (second lists)
extern const u16 *const set49CellListsB[]; // tile lists, indexed by the frame's roomNo and 15 + roomNo

// searchCell, 0x0206ffbc (original name, C++ linkage): steps along the direction of e->type from its cell until the
// cell kind matches the one it is looking for (at most 8 steps) and stores the cell in foundCell.
void searchCell(Entity *e);

#endif
