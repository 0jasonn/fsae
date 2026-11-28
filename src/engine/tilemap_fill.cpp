#include "engine/tilemap_fill.h"

// Writes sequential tile values into rows of an 8-bit map via halfword stores.
extern "C" void func_020c60b8(void *buffer, s32 width, s32 height, s32 stride, u32 tile) {
    u8 *dest = (u8 *)buffer;
    BOOL leadOdd = ((u32)dest & 1) == 1;
    BOOL oddWidth = (width % 2) == 1;
    BOOL trail = leadOdd ^ oddWidth;
    s32 pairs = width / 2;
    u16 *row = (u16 *)((u32)dest & ~1);
    s32 halfStride;
    s32 y;
    s32 x;
    u16 *p;

    if (leadOdd && !oddWidth) {
        pairs--;
    }
    halfStride = stride / 2;
    for (y = 0; y < height; y++) {
        x = 0;
        p = row;
        if (leadOdd) {
            row[0] = (row[1] & 0xff) | (tile << 8);
            p = row + 1;
            tile++;
        }
        for (; x < pairs; x++) {
            *p++ = tile | ((tile + 1) << 8);
            tile += 2;
        }
        if (trail) {
            *p = (p[1] & 0xff00) | tile;
            tile++;
        }
        row += halfStride;
    }
}

