#ifndef KNIFE_MESSAGE_CANVAS_CELLS_H
#define KNIFE_MESSAGE_CANVAS_CELLS_H

#include "types.h"
#include "knife/message/knife_canvas.h"
#include "knife/message/knife_glyph_draw.h"
#include "knife/message/tcl_text.h"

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

// Helpers for drawing into linear and block-layout NNSG2dCharCanvas cells.
extern "C" {
// Character index of the cell (cellX, cellY) in a canvas of widthCells x heightCells cells whose blocks are
// 1 << shiftX cells wide and 1 << shiftY cells high.
u32 CharCanvas_GetCharIndex1D(u32 cellX, u32 cellY, u32 widthCells, u32 heightCells, u32 shiftX, u32 shiftY);
// Fills the rectangle (startX, startY, countX, countY) of one cell with the fill word (canvasDepth 4 or 8).
void CanvasCell_FillRect(u8 *dst, s32 startX, s32 startY, s32 countX, s32 countY, u32 fill, s32 canvasDepth);
// Blits one glyph clipped to the cell that starts at info->dst (the twin of LetterChar).
void CharCanvas_LetterChar(LC_INFO *info);
// Fills the whole canvas with a colour (canvas_clear.cpp).
void Plane_ClearFill(const NNSG2dCharCanvas *canvas, u32 color);
// The same for a linear layout canvas, row by row.
void CharCanvas_ClearLine(const NNSG2dCharCanvas *canvas, u32 color);
// Linear layout: stride in cells is stored at canvas +0x10.
void CharCanvas_DrawGlyphLine(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                   const NNSG2dGlyph *glyph);
void CharCanvas_ClearAreaLine(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height);
// Block layout: the first two bytes at +0x10 give the horizontal and vertical block shifts.
void CharCanvas_DrawGlyph1D(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                   const NNSG2dGlyph *glyph);
void CharCanvas_ClearArea1D(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height);
}

#endif
