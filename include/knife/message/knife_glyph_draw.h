#ifndef KNIFE_MESSAGE_KNIFE_GLYPH_DRAW_H
#define KNIFE_MESSAGE_KNIFE_GLYPH_DRAW_H

#include "types.h"
#include "knife/message/knife_canvas.h"

struct NNSG2dFont;
struct NNSG2dGlyph;

// Parameters of LetterChar: one glyph clipped to the 8x8 character cell that starts at dst.
typedef struct LC_INFO {
    u8 *dst;          // 0x00: character data of the cell (one word per row at 4 bits, two at 8 bits)
    const u8 *glyph;  // 0x04: glyph bitmap
    s32 x;            // 0x08: glyph left edge in the cell (negative when it starts in the previous cell)
    s32 y;            // 0x0c: glyph top edge in the cell
    s32 width;        // 0x10: glyph width in pixels
    s32 height;       // 0x14: glyph height in pixels
    s32 rowBits;      // 0x18: bits of one glyph row
    s32 glyphDepth;   // 0x1c: bits per glyph pixel
    s32 canvasDepth;  // 0x20: bits per canvas pixel (4 or 8)
    s32 color;        // 0x24: palette index added to the glyph pixel value (the first colour index minus one)
} LC_INFO;

// Colour maps of 16 entries for the glyphs of the 4 bit canvases, one for each text state
extern const u8 *glyphColorMapTable[7];

void LetterChar(LC_INFO *info);                                                      // 0x020a004c
void Knife_DrawGlyphLine(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, int x, int y, int color,
                         const NNSG2dGlyph *glyph);                                  // 0x020a0378

#endif
