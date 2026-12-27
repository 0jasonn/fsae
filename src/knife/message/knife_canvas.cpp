#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_canvas.h"
#include "sdk/mi/mi_memory.h"
#include "knife/message/icon_canvas.h"
#include "sdk/math/math_minmax.h"
#include "knife/message/knife_message.h"
#include "knife/message/knife_glyph_draw.h"
#include "knife/message/tcl_text.h"

// Knife's character canvas drawing (0x0209fcc4 to 0x020a0508), after NNS g2d's char canvas: cell size and colour
// word helpers, clearing of cells, areas and the whole canvas, the glyph bit reader and the glyph drawing.

// Bytes of one 8x8 cell at the canvas colour depth: 64 pixels at 8 bits, 32 at 4 bits
s32 Knife_CharBytes(const NNSG2dCharCanvas *canvas) {
    return canvas->colorDepth * 64 / 8;
}

// SpreadColor32 (0x0209fcdc): fills a word with the colour of one pixel (4 or 8 bits for each pixel)
u32 SpreadColor32(const NNSG2dCharCanvas *canvas, int color) {
    u32 pattern;

    if (canvas->colorDepth == 4) {
        pattern = color | (color << 4);
        pattern |= pattern << 8;
        color = pattern | (pattern << 16);
    } else {
        pattern = color | (color << 8);
        color = pattern | (pattern << 16);
    }
    return color;
}

// ClearChar (0x0209fcfc, original name from the debug build): fills the rectangle (x, y, w, h) of one 8x8 cell at
// base with the colour spread over a word; depth is the number of bits per pixel (4 or 8)
void ClearChar(void *base, s32 x, s32 y, s32 w, s32 h, u32 fill, s32 depth) {
    u32 left, right, lo, hi;
    u32 *p, *end;
    if (w == 8 && h == 8) {
        MIi_CpuClearFast(fill, base, depth * 8);
        return;
    }
    if (depth == 4) {
        left = x * 4;
        right = 32 - (left + w * 4);
        lo = ((0xffffffffUL >> left) << (right + x * 4)) >> right;
        p = (u32 *)base + y;
        end = p + h;
        hi = fill & lo;
        lo = ~lo;
        for (; p < end; p++) {
            *p = (*p & lo) | hi;
        }
        return;
    }
    {
        u32 maskHi, maskLo;
        u32 bitsLo, bitsHi;
        left = x * 8;
        right = 64 - (left + w * 8);
        maskLo = 0xffffffffUL >> left;
        if (right >= 32) {
            s32 r = right - 32;
            maskLo = (maskLo << (left + r)) >> r;
        } else {
            maskLo <<= left;
        }
        maskHi = 0xffffffffUL << right;
        if (left >= 32) {
            s32 l = left - 32;
            maskHi = (maskHi >> (l + right)) << l;
        } else {
            maskHi >>= right;
        }
        p = (u32 *)base + y * 2;
        bitsHi = fill & maskHi;
        end = p + h * 2;
        bitsLo = fill & maskLo;
        maskLo = ~maskLo;
        maskHi = ~maskHi;
        for (; p < end; p += 2) {
            p[0] = (p[0] & maskLo) | bitsLo;
            p[1] = (p[1] & maskHi) | bitsHi;
        }
    }
}

// Knife_ClearAreaLine (0x0209fe2c, original name from the debug build): fills the rectangle (x, y, w, h) of a char
// canvas with one colour. The cells touched are cleared one by one with ClearChar, which gets the part of the cell
// that lies inside the rectangle.
void Knife_ClearAreaLine(const NNSG2dCharCanvas *canvas, int color, int x, int y, int w, int h) {
    s32 cx;
    s32 height;
    s32 endX;
    s32 bottom;
    u8 *cell;
    s32 bytes;
    s32 yh;
    u32 fill;
    s32 cellY;
    s32 endY;
    s32 xw;
    s32 right;
    s32 top;
    u8 *row;
    s32 left;
    s32 cellX;
    s32 depth;
    s32 rowStride;

    xw = x + w;
    yh = y + h;
    fill = SpreadColor32(canvas, color);
    cellY = y & ~7;
    cellX = x & ~7;
    endX = (xw + 7) & ~7;
    endY = (yh + 7) & ~7;
    bytes = Knife_CharBytes(canvas);
    rowStride = canvas->rowStride * bytes;
    depth = canvas->colorDepth;
    row = (u8 *)canvas->pBits + bytes * ((cellY / 8) * canvas->rowStride + cellX / 8);

    for (; cellY < endY; cellY += 8) {
        if (cellY < y) {
            top = y - cellY;
        } else {
            top = 0;
        }
        bottom = yh - cellY;
        if (bottom > 8) {
            bottom = 8;
        }
        height = bottom - top;
        cell = row;
        for (cx = cellX; cx < endX; cx += 8) {
            if (cx < x) {
                left = x - cx;
            } else {
                left = 0;
            }
            right = xw - cx;
            if (right > 8) {
                right = 8;
            }
            ClearChar(cell, left, top, right - left, height, fill, depth);
            cell += bytes;
        }
        row += rowStride;
    }
}

// Knife_ClearContinuous(NNSG2dCharCanvas const*, int) (0x0209ffb8): fills the whole canvas with one colour
void Knife_ClearContinuous(const NNSG2dCharCanvas *canvas, int color) {
    u32 spread = SpreadColor32(canvas, color);

    MIi_CpuClearFast(spread, canvas->pBits, canvas->width * canvas->height * Knife_CharBytes(canvas));
}

// NNSi_G2dBitReaderRead(NNSiG2dBitReader*, int) (0x0209ffec): reads bits most significant first
u32 NNSi_G2dBitReaderRead(NNSiG2dBitReader *reader, int bits) {
    int left = reader->bitsLeft;
    u32 cur = reader->bitBuf;
    u32 value;

    if (left < bits) {
        u8 *src = reader->ptr;
        int remain = bits - left;

        reader->ptr = src + 1;
        reader->bitBuf = *src;
        reader->bitsLeft = 8;
        value = NNSi_G2dBitReaderRead(reader, remain) | (cur << remain);
    } else {
        int rest = left - bits;

        value = cur >> rest;
        reader->bitsLeft = rest;
    }
    return value & (0xff >> (8 - bits));
}

// LetterChar(LC_INFO*) (0x020a004c): draws the part of one glyph that falls into the character cell at info->dst. Pixel value 0
// is transparent; on a 4 bit canvas all other pixels get entry 4 of the current colour map.
void LetterChar(LC_INFO *info) {
    const u8 *glyph;
    int x;
    int srcX;
    int srcY;
    int y;
    u32 xStart;
    int bit;
    int yStart;
    u32 *row;
    u32 *rowEnd;
    u32 rowBits;
    u32 xEnd;
    int yEnd;
    u32 pos;
    int depth;
    u32 *dst;

    x = info->x;
    y = info->y;
    xStart = MATH_IMax(x, 0);
    yStart = MATH_IMax(y, 0);
    xEnd = MATH_IMin(8, x + info->width);
    yEnd = MATH_IMin(8, y + info->height);
    srcY = -MATH_IMin(y, 0);
    srcX = -MATH_IMin(x, 0);
    const int glyphDepth = info->glyphDepth;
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
            NNSi_G2dBitReaderRead(&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 4) {
                if (NNSi_G2dBitReaderRead(&reader, glyphDepth) != 0) {
                    u32 value = color + glyphColorMapTable[*(u32 *)&msgSelectState[4]][4];
                    word = (word & ~(0xf << pos)) | (value << pos);
                }
            }
            *row = word;
            bit += rowBits;
        }
    } else {
        int color = info->color;
        u32 *dst = (u32 *)info->dst;
        u32 *row = dst + yStart * 2;
        u32 *rowEnd = dst + yEnd * 2;

        for (; row < rowEnd; row += 2) {
            NNSiG2dBitReader reader;
            u32 low = row[0];
            u32 high = row[1];

            NNSi_G2dBitReaderInit(&reader, glyph + (u32)bit / 8);
            NNSi_G2dBitReaderRead(&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 8) {
                int value = NNSi_G2dBitReaderRead(&reader, glyphDepth);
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

// Return the first character cell touched by the clipped icon rectangle.
// Negative pixel offsets are preserved for CopyNotZero to clip within that cell.
extern "C" void *getCanvasBase(int *outX, int *outY, const NNSG2dCharCanvas *canvas, int x, int y, int w, int h) {
    const int charBytes = Knife_CharBytes(canvas);
    int width = w & 0xff;
    int height = h & 0xff;
    u32 canvasWidth = canvas->width;
    u32 canvasHeight = canvas->height;
    u8 *bits = (u8 *)canvas->pBits;

    if (width == 0) {
        return NULL;
    }

    if (x + width < 0 || y + height < 0) {
        return NULL;
    }

    int right = x + width;
    int bottom = y + height;
    width = 0;
    if (x > 0) {
        width = (u32)x >> 3;
    }
    height = 0;
    if (y > 0) {
        height = (u32)y >> 3;
    }
    right = (u32)(right + 7) >> 3;
    if (canvasWidth <= (u32)right) {
        right = canvasWidth;
    }
    bottom = (u32)(bottom + 7) >> 3;
    if (canvasHeight <= (u32)bottom) {
        bottom = canvasHeight;
    }

    canvasHeight = bottom - height;
    canvasWidth = right - width;
    if ((s32)canvasWidth < 0 || (s32)canvasHeight < 0) {
        return NULL;
    }

    u8 *base = bits + charBytes * (canvas->rowStride * height + width);
    *outX = x >= 0 ? x & 7 : x;
    *outY = y >= 0 ? y & 7 : y;
    return base;
}

#define FONT_BITMAP(font) ((font)->data->bitmap)

// Knife_DrawGlyphLine (0x020a0378, original name from the debug build): draws one glyph at pixel (x, y) of the canvas,
// clipped to the canvas, one 8x8 character cell at a time.
void Knife_DrawGlyphLine(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, int x, int y, int color,
                         const NNSG2dGlyph *glyph) {
    u8 *bits;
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
    s32 rowSkip;
    LC_INFO info;
    s32 charBytes;
    charBytes = Knife_CharBytes(canvas);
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
            LetterChar(&info);
            cell += charBytes;
        }
        cell += rowSkip;
    }
}
