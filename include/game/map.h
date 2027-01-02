#ifndef GAME_MAP_H
#define GAME_MAP_H

// Map and collision cells (src/game/map.cpp).
#include "engine/functions.h"

// Kind of ground of each cell kind, from the first Zelda resource archive (loaded by src/knife/app/knife_app.cpp)
extern const u16 *data_02171e10;

int GetActTile(u16 cell, u16 layer); // kind of ground of a cell (gba/gba_cell.s)
extern const u16 puyoAnkyoCellTable[]; // defined in game/frontcheck.cpp, used by PuyoAnkyo
void PuyoAnkyo(u16 x, u16 y);


// How cells react to hits (gba/gba_core.s, gba/gba_enemy.s)
typedef struct HitCellEntry {
    u16 hitKinds; // one bit for each kind of hit that changes the cell
    u8 unk_02[6]; // effect and new cell, see HitCell in gba/gba_misc.s
} HitCellEntry;

extern "C" {
extern const u16 hitCellKinds[]; // pairs of cell kind and index into hitCellTable, 0 at the end
extern const HitCellEntry hitCellTable[];
}

#endif
