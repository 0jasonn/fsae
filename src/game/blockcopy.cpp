#include "engine/functions.h"
#include "global.h"

// Block copy into a screen map.

// Copies a block of width halfwords per row into a screen map 32 wide (64 with bit 15 of flags); the other bits of
// flags give the number of rows.
void BlockCopy(u16 *dst, u16 *src, u16 width, u16 flags) {
    u16 stride;
    u16 i;

    stride = (flags & 0x8000) ? 0x40 - width : 0x20 - width;
    flags &= 0x7fff;
    do {
        for (i = 0; i < width; i++) {
            *dst++ = *src++;
        }
        dst += stride;
        flags--;
    } while (flags != 0);
}
