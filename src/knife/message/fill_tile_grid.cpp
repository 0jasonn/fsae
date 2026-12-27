#include "engine/functions.h"

// Fills a width x height area of a screen buffer row by row with consecutive tile numbers starting at tile, with the
// given palette number; pitch is the length of a buffer row in entries.
void TileMap_FillSequentialLinear(u16 *dst, s32 width, s32 height, s32 pitch, s32 tile, s32 palette) {
    u16 paletteBits = (u16)((u32)palette << 12);
    s32 x, y;

    for (y = 0; y < height; ++y) {
        u16 *row = dst;
        for (x = 0; x < width; ++x) {
            *row++ = (u16)(tile++ | paletteBits);
        }
        dst += pitch;
    }
}
