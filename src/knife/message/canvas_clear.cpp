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

// Fills the rows of a linear layout canvas (rowStride cells from one row to the next) with the fill word.
static inline void ClearLinearRows(const NNSG2dCharCanvas *canvas, u32 data) {
    u8 *line = (u8 *)canvas->pBits;
    s32 charBytes = GetCharBytes(canvas);
    s32 lineSize = charBytes * canvas->rowStride;
    u32 lineWidth = charBytes * canvas->width;
    for (s32 i = 0; i < (s32)canvas->height; i++) {
        MIi_CpuClearFast(data, line, lineWidth);
        line += lineSize;
    }
}

// CharCanvas_ClearLine (0x020c59d4): clear operation of the linear layout canvases.
void CharCanvas_ClearLine(const NNSG2dCharCanvas *canvas, u32 color) {
    SpreadColorInPlace(color, canvas->colorDepth);
    ClearLinearRows(canvas, color);
}
