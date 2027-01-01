#ifndef GAME_MAP_H
#define GAME_MAP_H

// Map and collision cells (src/game/map.cpp).
#include "engine/functions.h"

// Thumb helper at 0x02083d00: returns non-0x43 when the cell at (x, y) is not the one checked by isAnkyo.
int GetActTile(u16 x, u16 y);
extern const u16 puyoAnkyoCellTable[]; // defined in game/frontcheck.cpp, used by PuyoAnkyo
void PuyoAnkyo(u16 x, u16 y);

#endif
