#ifndef ENGINE_FLOOR_PARTS_STATE_H
#define ENGINE_FLOOR_PARTS_STATE_H

#include "types.h"

// Floor parts / iroyuka state. These are separate variables (0x0216f820-0x0216fb34), defined at the end of
// src/game/floor_init.cpp: mwcc places them in .bss by size, and FloorInit only matches when they are its own.

// One entry of the iroyuka table: the cell to match and the cell flags passed to RewCellOne
typedef struct IroyukaCellEntry {
    u16 cell;
    u16 flags;
} IroyukaCellEntry;

extern u8 floorPartsFlags;                 // 0x0216f820: cleared by parts_init; frame_select tests bit 0x10
extern u8 floorUnk01;                      // 0x0216f821: cleared by FloorInit
extern u16 currentPartId;                  // 0x0216f822: part id of the part being set (parts_set)
extern u32 iroyukaIndex;                   // 0x0216f824: player index + 1 (ChangeIroyuka); UpdateIroyuka clears it
extern u32 iroyukaCount;                   // 0x0216f828: number of entries of iroyukaCells, counted up by FloorInit
extern u16 floorPartCells[4];               // cell per player
extern void *partHistory[0x20];          // recent part entries (historyCheck), copied to pastPartHistory
extern void *pastPartHistory[0x20];          // past part entries (pasthistoryCheck)
extern IroyukaCellEntry iroyukaCells[0x80];

#endif
