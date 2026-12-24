#include "engine/functions.h"
#include "global.h"

// Offset of the first of n tiles (16 pixels each) that are centred on a point
static inline int CenteredTileOffset(u32 n) {
    return (n >> 1) * 16 - ((n & 1) ^ 1) * 8;
}

// TaimatuIgnition, 0x02065588: calls func_0208a240 for every tile of a square around the entity, 3 by 3 tiles, or 4 by 4
// for kind 5 outside wireless play.
void TaimatuIgnition(Entity *e, u16 kind) {
    int x;
    int y;
    u8 row;
    u8 col;
    u8 count;

    count = 3;
    if (kind == 5) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            count = 4;
        }
    }
    y = CenteredTileOffset(count);
    for (row = count; row != 0; row--) {
        x = CenteredTileOffset(count);
        for (col = count; col != 0; col--) {
            func_0208a240(e, kind, (u16)(e->x.HALF.HI + x), (u16)(e->y.HALF.HI + y));
            x -= 16;
        }
        y -= 16;
    }
}
