#include "knife/message/canvas_cells.h"
#include "engine/record_init.h"
#include "engine/clz.h"
#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_box_api.h"
#include "sdk/mi/mi_memory.h"
#include "knife/message/knife_canvas.h"
#include "sdk/math/math_minmax.h"
#include "engine/bitstream.h"
#include "types.h"

// NITRO-System 2D character canvas (0x020c5180 to 0x020c5dd8): cell index in block layouts, the OBJ shape table lookup,
// filling of cells, glyph drawing and the clear operations of the linear and block layouts. Names are provisional.

static inline u32 LowBits(u32 value, u32 bits) { return value & ~(~0 << bits); }

static inline s32 ClampLog2(s32 cells) {
    return cells >= 8 ? 3 : 31 - CountLeadingZeros(cells);
}

// The canvas is split into an area of whole blocks and, to its right and below it, strips too narrow for the
// block shape. Each strip is handled by another pass with the block shape that fits it.
u32 CharCanvas_GetCharIndex1D(u32 cellX, u32 cellY, u32 widthCells, u32 heightCells, u32 shiftX, u32 shiftY) {
    u32 fullHeight;
    u32 fullWidth;
    u32 offset = 0;

    for (;;) {
        fullHeight = heightCells & (~0 << shiftY);
        fullWidth = widthCells & (~0 << shiftX);
        if (fullHeight <= cellY) {
            offset += widthCells * fullHeight;
            if (fullWidth > cellX) {
                widthCells = fullWidth;
                cellY -= fullHeight;
                heightCells -= fullHeight;
            } else {
                heightCells -= fullHeight;
                offset += fullWidth * heightCells;
                cellX -= fullWidth;
                cellY -= fullHeight;
                widthCells -= fullWidth;
            }
        } else {
            u32 lowY = ~(~0 << shiftY);
            if (fullWidth <= cellX) {
                offset += fullWidth * fullHeight;
                heightCells = fullHeight;
                cellX -= fullWidth;
                widthCells -= fullWidth;
            } else {
                offset += fullWidth * (cellY & (~0 << shiftY));
                return offset + ((cellX & (~0 << shiftX)) << shiftY) + ((cellY & lowY) << shiftX) +
                       LowBits(cellX, shiftX);
            }
        }
        {
            s32 widthLog = ClampLog2(widthCells);
            s32 heightLog = ClampLog2(heightCells);
            const RecordShapeEntry *entry = &recordShapeTable.entry[heightLog][widthLog];

            shiftX = entry->shape;
            shiftY = entry->size;
        }
    }
}

extern "C" u8 obj_oamShapeTable[];

// CharCanvas_GetObjShape (provisional name): the word in the 16-byte row at obj_oamShapeTable + self[1] * 16, indexed by self[0].
u32 CharCanvas_GetObjShape(u8 *self) {
    u8 *row;

    row = obj_oamShapeTable + self[1] * 16;
    return ((u32 *)row)[self[0]];
}

// CanvasCell_FillRect (0x020c5284, provisional name): fills the rectangle (startX, startY, countX, countY) of one 8x8 character cell with the fill word. A whole cell is
// cleared directly; otherwise the pixel columns are selected with a mask (one word a row at 4 bits a pixel, two words
// a row at 8 bits a pixel).
void CanvasCell_FillRect(u8 *dst, s32 startX, s32 startY, s32 countX, s32 countY, u32 fill, s32 canvasDepth) {
    if (countX == 8 && countY == 8) {
        MIi_CpuClearFast(fill, dst, canvasDepth << 3);
    } else if (canvasDepth == 4) {
        u32 start;
        u32 mask;
        u32 *line;
        u32 shift;
        u32 data;
        u32 *lineEnd;

        start = startX * 4;
        shift = 32 - (start + countX * 4);
        mask = 0xffffffff;
        mask >>= start;
        mask <<= shift + startX * 4;
        line = (u32 *)dst + startY;
        lineEnd = line + countY;
        data = fill & (mask >> shift);
        mask = ~(mask >> shift);
        for (; line < lineEnd; line++) {
            *line = (*line & mask) | data;
        }
    } else {
        u32 lowMask;
        u32 lowData;
        u32 bits;
        u32 highData;
        u32 highMask;
        u32 over;
        u32 *line;
        u32 *lineEnd;

        startX *= 8;
        countX = 64 - (startX + countX * 8);
        lowMask = 0xffffffff;
        lowMask >>= startX;
        if ((u32)countX >= 32) {
            over = countX - 32;
            lowMask = (lowMask << (startX + over)) >> over;
        } else {
            lowMask <<= startX;
        }
        bits = 0xffffffff << countX;
        if ((u32)startX >= 32) {
            over = startX - 32;
            highMask = (bits >> (over + countX)) << over;
        } else {
            highMask = bits >> countX;
        }
        line = (u32 *)dst + startY * 2;
        lineEnd = line + countY * 2;
        highData = fill & highMask;
        lowData = fill & lowMask;
        lowMask = ~lowMask;
        highMask = ~highMask;
        for (; line < lineEnd; line += 2) {
            line[0] = (line[0] & lowMask) | lowData;
            line[1] = (line[1] & highMask) | highData;
        }
    }
}

#define FONT_BITMAP(font) ((font)->data->bitmap)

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

// CharCanvas_ClearAreaLine (provisional name): clearArea of the linear layout canvases: fills the rectangle cell by cell.
void CharCanvas_ClearAreaLine(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height) {
    s32 cy;
    s32 xEnd;
    s32 cx;
    s32 countY;
    s32 yEnd;
    s32 cyEnd;
    u8 *rowCell;
    s32 cxEnd;
    s32 cx0;
    s32 startY;
    s32 charBytes;
    s32 depth;
    s32 rowAdvance;
    u8 *cell;
    depth = canvas->colorDepth;
    xEnd = x + width;
    yEnd = y + height;
    SpreadColorInPlace(color, depth);
    cx0 = x & ~7;
    cxEnd = (xEnd + 7) & ~7;
    cy = y & ~7;
    cyEnd = (yEnd + 7) & ~7;
    charBytes = depth * 8 * 8 / 8;
    rowAdvance = canvas->rowStride * charBytes;
    rowCell = (u8 *)canvas->pBits + charBytes * (cy / 8 * canvas->rowStride + cx0 / 8);
    for (; cy < cyEnd; cy += 8) {
        startY = cy < y ? y - cy : 0;
        countY = (yEnd - cy > 8 ? 8 : yEnd - cy) - startY;
        for (cell = rowCell, cx = cx0; cx < cxEnd; cx += 8) {
            s32 startX = cx < x ? x - cx : 0;
            s32 endX = (xEnd - cx > 8 ? 8 : xEnd - cx);
            CanvasCell_FillRect(cell, startX, startY, endX - startX, countY, color, depth);
            cell += charBytes;
        }
        rowCell += rowAdvance;
    }
}

// CharCanvas_ClearArea1D (provisional name): clearArea of the block layout canvases: fills the rectangle cell by cell.
void CharCanvas_ClearArea1D(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height) {
    s32 charBytes;
    s32 cx;
    s32 countY;
    s32 cy;
    s32 xEnd;
    NNSG2dCharCanvasBlockShifts blockShifts;
    s32 column;
    s32 yEnd;
    s32 cyEnd;
    u8 *bits;
    s32 cxEnd;
    s32 column0;
    s32 cx0;
    u32 shiftY;
    s32 startY;
    s32 depth;
    u32 shiftX;
    u32 canvasHeight;
    s32 row;
    u32 canvasWidth;
    depth = canvas->colorDepth;
    xEnd = x + width;
    yEnd = y + height;
    SpreadColorInPlace(color, depth);
    cx0 = x & ~7;
    cyEnd = (yEnd + 7) & ~7;
    cxEnd = (xEnd + 7) & ~7;
    blockShifts = canvas->blockShifts;
    cy = y & ~7;
    canvasWidth = canvas->width;
    charBytes = canvas->colorDepth * 8 * 8 / 8;
    canvasHeight = canvas->height;
    column0 = cx0 / 8;
    shiftX = blockShifts.x;
    bits = (u8 *)canvas->pBits;
    row = cy / 8;
    shiftY = blockShifts.y;
    for (; cy < cyEnd; cy += 8) {
        startY = cy < y ? y - cy : 0;
        countY = (yEnd - cy > 8 ? 8 : yEnd - cy) - startY;
        column = column0;
        for (cx = cx0; cx < cxEnd; cx += 8) {
            u32 index = CharCanvas_GetCharIndex1D(column, row, canvasWidth, canvasHeight, shiftX, shiftY);
            s32 startX = cx < x ? x - cx : 0;
            s32 endX = (xEnd - cx > 8 ? 8 : xEnd - cx);
            CanvasCell_FillRect(bits + charBytes * index, startX, startY, endX - startX, countY, color, depth);
            column++;
        }
        row++;
    }
}
