#include "global.h"
#include "types.h"
#include "knife/message/canvas_cells.h"
#include "sdk/mi/mi_memory.h"

// Bytes of one 8x8 character cell.
static inline s32 GetCharBytes(const NNSG2dCharCanvas *canvas) {
    return canvas->colorDepth * 8 * 8 / 8;
}

// Replicates a colour number to all pixels of a word (nibbles for 4 bits per pixel, bytes otherwise).
static inline void SpreadColorInPlace(u32 &color, s32 bpp) {
    u32 spread;

    if (bpp == 4) {
        spread = color | (color << 4);
        spread |= spread << 8;
        color = spread | (spread << 16);
        return;
    }
    spread = color | (color << 8);
    color = spread | (spread << 16);
}

// Plane_ClearFill (provisional name): fills all width * height cells of the canvas with the colour.
void Plane_ClearFill(const NNSG2dCharCanvas *canvas, u32 color) {
    SpreadColorInPlace(color, canvas->colorDepth);
    MIi_CpuClearFast(color, canvas->pBits, canvas->width * canvas->height * GetCharBytes(canvas));
}
