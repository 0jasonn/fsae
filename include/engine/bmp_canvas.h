#ifndef ENGINE_BMP_CANVAS_H
#define ENGINE_BMP_CANVAS_H

// Character canvas that draws into a 16-bit bitmap (src/engine/bmp_canvas.cpp, provisional names).

#include "knife/message/knife_canvas.h"

extern "C" {
extern const NNSG2dCharCanvasOps data_020deed4; // BmpCanvas_DrawGlyph (draw), BmpCanvas_Clear, BmpCanvas_ClearArea
void BmpCanvas_DrawGlyph(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                   const NNSG2dGlyph *glyph);
void BmpCanvas_Init(NNSG2dCharCanvas *canvas, void *pixels, u32 width, u32 height, u32 depth, const void *clip);
void BmpCanvas_Clear(void);
void BmpCanvas_ClearArea(void);
}

#endif
