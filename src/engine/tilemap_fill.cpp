#include "engine/functions.h"
#include "engine/tilemap_fill.h"

// TileMap_FillSequential (0x020c6008, provisional name): writes sequential tile numbers (with the palette in bits 12-15) into a width x height rectangle of the BG map at
// (x, y). Maps wider than 32 cells are stored as 32x32 screen blocks, two blocks to a row.
extern "C" void TileMap_FillSequential(void *screen, s32 width, s32 height, s32 x, s32 y, s32 pitch, s32 tile, s32 palette) {
    u16 *map = (u16 *)screen;

    if (pitch <= 0x20) {
        TileMap_FillSequentialLinear(map + (pitch * y + x), width, height, pitch, tile, palette);
    } else {
        s32 endCol = x + width;
        s32 endRow = y + height;
        u16 attr = palette << 12;

        for (; y < endRow; y++) {
            s32 col;
            s32 blockRow = y < 0x20 ? y : y + 0x20;
            u16 *line = map + blockRow * 0x20;

            for (col = x; col < endCol; col++) {
                s32 blockCol = col;

                if (blockCol >= 0x20) {
                    blockCol += 0x3e0;
                }
                line[blockCol] = tile | attr;
                tile++;
            }
        }
    }
}

// Writes sequential tile values into rows of an 8-bit map via halfword stores.
extern "C" void TileMap_FillSequential8(void *buffer, s32 width, s32 height, s32 stride, u32 tile) {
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
