#ifndef GAME_MAP_H
#define GAME_MAP_H

// Map and collision cells (src/game/map.cpp).
#include "engine/functions.h"

// Kind of ground of each cell kind, from the first Zelda resource archive (loaded by src/knife/app/knife_app.cpp)
extern const u16 *data_02171e10;

int GetActTile(u16 cell, u16 layer); // kind of ground of a cell (gba/gba_cell.s)
extern const u16 puyoAnkyoCellTable[]; // defined in game/frontcheck.cpp, used by PuyoAnkyo
void PuyoAnkyo(u16 x, u16 y);

#endif
