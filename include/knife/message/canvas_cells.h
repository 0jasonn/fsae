#ifndef KNIFE_MESSAGE_CANVAS_CELLS_H
#define KNIFE_MESSAGE_CANVAS_CELLS_H

#include "types.h"
#include "knife/message/knife_canvas.h"
#include "knife/message/knife_glyph_draw.h"
#include "knife/message/tcl_text.h"

// Drawing into the 8x8 cells of an NNSG2dCharCanvas whose cells are laid out in blocks (the block shape is two shift
// counts packed into the halfword at +0x10 of the canvas). The sibling at 0x020c5a54 handles the continuous layout.
extern "C" {
// Character index of the cell (cellX, cellY) in a canvas of widthCells x heightCells cells whose blocks are
// 1 << shiftX cells wide and 1 << shiftY cells high.
u32 func_020c5180(u32 cellX, u32 cellY, u32 widthCells, u32 heightCells, u32 shiftX, u32 shiftY);
// Fills the rectangle (startX, startY, countX, countY) of one cell with the fill word (canvasDepth 4 or 8).
void func_020c5284(u8 *dst, s32 startX, s32 startY, s32 countX, s32 countY, u32 fill, s32 canvasDepth);
// Blits one glyph clipped to the cell that starts at info->dst (the twin of LetterChar).
void func_020c53b4(LC_INFO *info);
// Draws one glyph at pixel (x, y) of the block-layout canvas.
void CanvasBlock_DrawGlyph(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                           const NNSG2dGlyph *glyph);
// Fills the pixel rectangle (x, y, width, height) of the block-layout canvas with one colour.
void CanvasBlock_ClearArea(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height);
}

#endif
