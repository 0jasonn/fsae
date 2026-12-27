#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"

// Door cell rewrite (rewDoor).

extern "C" void knife_rewDoor(Entity *e, const u16 *table);

// Writes the six cell ids of table around the door cell under e; the layout depends on the door's direction (type & 3).
void knife_rewDoor(Entity *e, const u16 *table) {
    s32 cell;

    cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    switch (e->type & 3) {
    case 0:
        RewCell(table[0], (u16)(cell - 0x41), 0x8000);
        RewCell(table[1], (u16)(cell - 0x40), 0x8000);
        RewCell(table[2], (u16)(cell - 0x3f), 0x8000);
        RewCell(table[3], (u16)(cell - 1), 0x4000);
        RewCell(table[4], (u16)(cell), 0x4000);
        RewCell(table[5], (u16)(cell + 1), 0x4000);
        break;
    case 1:
        RewCell(table[0], (u16)(cell - 0x40), 0x4000);
        RewCell(table[1], (u16)(cell - 0x3f), 0x8000);
        RewCell(table[2], (u16)(cell), 0x4000);
        RewCell(table[3], (u16)(cell + 1), 0x8000);
        RewCell(table[4], (u16)(cell + 0x40), 0x4000);
        RewCell(table[5], (u16)(cell + 0x41), 0x8000);
        break;
    case 2:
        RewCell(table[0], (u16)(cell - 1), 0x4000);
        RewCell(table[1], (u16)(cell), 0x4000);
        RewCell(table[2], (u16)(cell + 1), 0x4000);
        RewCell(table[3], (u16)(cell + 0x3f), 0x8000);
        RewCell(table[4], (u16)(cell + 0x40), 0x8000);
        RewCell(table[5], (u16)(cell + 0x41), 0x8000);
        break;
    case 3:
        RewCell(table[0], (u16)(cell - 0x41), 0x8000);
        RewCell(table[1], (u16)(cell - 0x40), 0x4000);
        RewCell(table[2], (u16)(cell - 1), 0x8000);
        RewCell(table[3], (u16)(cell), 0x4000);
        RewCell(table[4], (u16)(cell + 0x3f), 0x8000);
        RewCell(table[5], (u16)(cell + 0x40), 0x4000);
        break;
    }
}
