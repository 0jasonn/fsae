#include "global.h"
#include "types.h"
#include "knife/message/canvas_cells.h"
#include "sdk/mi/mi_memory.h"

// Bytes of one 8x8 character cell.
static inline s32 GetCharBytes(const NNSG2dCharCanvas *canvas) {
    return canvas->colorDepth * 8 * 8 / 8;
}

// Plane_ClearFill (provisional name): fills all width * height cells of the canvas with the colour.
void Plane_ClearFill(const NNSG2dCharCanvas *canvas, u32 color) {
    SpreadColorInPlace(color, canvas->colorDepth);
    MIi_CpuClearFast(color, canvas->pBits, canvas->width * canvas->height * GetCharBytes(canvas));
}
