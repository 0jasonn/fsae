#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/cellcommon.h"
#include "actor/enemy/rewcell_one.h"
#include "game/area_origin.h"

// Functions in this file (original names from the debug build):
//   frame_block_set

// Two offset tables (u16 at 4-byte stride, indexed by the block kind)

// Sets the cell of one frame block: tile offsets come from the kind table, the cell is converted to 64-cell rows
void frame_block_set(u16 x, u16 y, u16 cell, u8 kind) {
    u16 tileX;
    u16 tileY;

    tileX = y + areaOriginsY[kind * 2]; tileY = x + areaOrigins[kind * 2];
    RewCellOne(0x136, (tileY >> 4) | (tileX >> 4 << 6), cell);
}
