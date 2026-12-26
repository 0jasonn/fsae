#include "engine/functions.h"
#include "knife/message/knife_canvas.h"
#include "sdk/math/math_minmax.h"
#include "engine/bitstream.h"
#include "global.h"
#include "knife/message/canvas_cells.h"

#define FONT_BITMAP(font) (((const NNSG2dFontResource *)(font)->data)->bitmap)

// CharCanvas_LetterChar (0x020c53b4): draws the part of one glyph that falls into the character cell at info->dst; pixel value 0 is
// transparent, the others get the colour base added. The twin of LetterChar.
void CharCanvas_LetterChar(LC_INFO *info) {
    int bit;
    const u8 *glyph;
    int glyphDepth;
    u32 xStart;
    int yStart;
    int srcX;
    int rowBits;
    int y;
    int srcY;
    u32 *dst;
    u32 *row;
    u32 xEnd;
    int x;
    u32 pos;
    u32 *rowEnd;
    int depth;
    int yEnd;

    x = info->x;
    y = info->y;
    xStart = MATH_IMax(x, 0);
    yStart = MATH_IMax(y, 0);
    xEnd = MATH_IMin(8, x + info->width);
    yEnd = MATH_IMin(8, y + info->height);
    srcY = -MATH_IMin(y, 0);
    srcX = -MATH_IMin(x, 0);
    glyphDepth = info->glyphDepth;
    rowBits = info->rowBits;
    bit = srcY * rowBits + glyphDepth * srcX;
    depth = info->canvasDepth;
    xStart *= depth;
    xEnd *= depth;
    glyph = info->glyph;

    if (depth == 4) {
        int color = info->color;

        dst = (u32 *)info->dst;
        row = dst + yStart;
        rowEnd = dst + yEnd;
        for (; row < rowEnd; row++) {
            NNSiG2dBitReader reader;
            u32 word = *row;

            NNSi_G2dBitReaderInit(&reader, glyph + (u32)bit / 8);
            BitStream_ReadBits((u8 *)&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 4) {
                int value = BitStream_ReadBits((u8 *)&reader, glyphDepth);
                if (value != 0) {
                    word = (word & ~(0xf << pos)) | ((color + value) << pos);
                }
            }
            *row = word;
            bit += rowBits;
        }
    } else {
        int color = info->color;

        dst = (u32 *)info->dst;
        row = dst + yStart * 2;
        rowEnd = dst + yEnd * 2;
        for (; row < rowEnd; row += 2) {
            NNSiG2dBitReader reader;
            u32 low = row[0];
            u32 high = row[1];

            NNSi_G2dBitReaderInit(&reader, glyph + (u32)bit / 8);
            BitStream_ReadBits((u8 *)&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 8) {
                int value = BitStream_ReadBits((u8 *)&reader, glyphDepth);
                if (value != 0) {
                    if (pos < 32) {
                        low = (low & ~(0xff << pos)) | ((color + value) << pos);
                    } else {
                        high = (high & ~(0xff << (pos - 32))) | ((color + value) << (pos - 32));
                    }
                }
            }
            row[1] = high;
            row[0] = low;
            bit += rowBits;
        }
    }
}

// CharCanvas_DrawGlyphLine (0x020c55e8): draws one glyph on a canvas with linear layout, clipped to the canvas, cell by cell.
void CharCanvas_DrawGlyphLine(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                   const NNSG2dGlyph *glyph) {
    s32 pixelX;
    s32 minX;
    u32 canvasWidth;
    s32 columns;
    s32 minY;
    u8 *cell;
    u32 canvasHeight;
    s32 left;
    s32 height;
    s32 width;
    s32 right;
    s32 bottom;
    s32 top;
    s32 rows;
    u8 *bits;
    s32 rowSkip;
    LC_INFO info;
    s32 charBytes;
    charBytes = canvas->colorDepth * 64 / 8;
    canvasHeight = canvas->height;
    width = glyph->width->width;
    canvasWidth = canvas->width;
    bits = (u8 *)canvas->pBits;
    height = FONT_BITMAP(font)->cellHeight;
    if (width == 0) {
        return;
    }
    if (x + width < 0 || y + height < 0) {
        return;
    }
    left = x <= 0 ? 0 : (u32)x >> 3;
    top = y <= 0 ? 0 : (u32)y >> 3;
    right = (u32)(x + width + 7) >> 3;
    if ((u32)right >= canvasWidth) {
        right = canvasWidth;
    }
    bottom = (u32)(y + height + 7) >> 3;
    if ((u32)bottom >= canvasHeight) {
        bottom = canvasHeight;
    }
    columns = right - left;
    rows = bottom - top;
    if (columns < 0 || rows < 0) {
        return;
    }
    cell = bits + charBytes * (canvas->rowStride * top + left);
    rowSkip = charBytes * (canvas->rowStride - columns);
    if (x >= 0) {
        x &= 7;
    }
    if (y >= 0) {
        y &= 7;
    }
    info.glyph = glyph->bitmap;
    info.color = color - 1;
    info.height = height;
    info.width = width;
    info.glyphDepth = FONT_BITMAP(font)->bitsPerPixel;
    info.canvasDepth = canvas->colorDepth;
    info.rowBits = info.glyphDepth * FONT_BITMAP(font)->cellWidth;
    minX = x - columns * 8;
    minY = y - rows * 8;
    for (; y > minY; y -= 8) {
        pixelX = x;
        info.y = y;
        for (; pixelX > minX; pixelX -= 8) {
            info.dst = cell;
            info.x = pixelX;
            CharCanvas_LetterChar(&info);
            cell += charBytes;
        }
        cell += rowSkip;
    }
}

// CharCanvas_DrawGlyph1D (0x020c577c): draws one glyph on a canvas with block layout, clipped to the canvas, cell by cell.
#pragma opt_lifetimes off
void CharCanvas_DrawGlyph1D(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
                   const NNSG2dGlyph *glyph) {
    s32 pixelX;
    s32 charBytes;
    u32 canvasWidth;
    s32 columns;
    u32 canvasHeight;
    s32 left;
    s32 rows;
    s32 bottom;
    s32 width;
    s32 right;
    s32 height;
    s32 top;
    LC_INFO info;
    charBytes = canvas->colorDepth * 64 / 8;
    height = FONT_BITMAP(font)->cellHeight;
    width = glyph->width->width;
    canvasWidth = canvas->width;
    int cells = canvas->height;
    canvasHeight = cells;
    if (width == 0) {
        return;
    }
    if (x + width < 0 || y + height < 0) {
        return;
    }
    left = x <= 0 ? 0 : (u32)x >> 3;
    top = y <= 0 ? 0 : (u32)y >> 3;
    right = (u32)(x + width + 7) >> 3;
    if ((u32)right >= canvasWidth) {
        right = canvasWidth;
    }
    bottom = (u32)(y + height + 7) >> 3;
    if ((u32)bottom >= canvasHeight) {
        bottom = canvasHeight;
    }
    columns = right - left;
    rows = bottom - top;
    if (columns < 0 || rows < 0) {
        return;
    }
    if (x >= 0) {
        x &= 7;
    }
    if (y >= 0) {
        y = y & 7;
    }
    info.glyph = glyph->bitmap;
    info.width = width;
    info.color = color - 1;
    info.height = height;
    info.glyphDepth = FONT_BITMAP(font)->bitsPerPixel;
    info.canvasDepth = canvas->colorDepth;
    info.rowBits = info.glyphDepth * FONT_BITMAP(font)->cellWidth;

    {
        const s32 minX = x - columns * 8;
        const NNSG2dCharCanvasBlockShifts param = canvas->blockShifts;
        const s32 minY = y - rows * 8;
        u8 *const bits = (u8 *)canvas->pBits;
        const u32 widthCells = canvas->width;
        const u32 heightCells = canvas->height;
        const u32 shiftX = param.x;
        const u32 shiftY = param.y;

        for (; y > minY; y -= 8) {
            s32 cellX = left;

            info.y = y;
            pixelX = x;
            while (pixelX > minX) {
                {
                    u32 cell = CharCanvas_GetCharIndex1D(cellX, top, widthCells, heightCells, shiftX, shiftY);
                    info.dst = bits + cell * charBytes;
                }
                info.x = pixelX;
                CharCanvas_LetterChar(&info);
                cellX++;
                pixelX -= 8;
            }
            top++;
        }
    }
}
#pragma opt_lifetimes reset
