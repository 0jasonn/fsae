#include "engine/functions.h"
#include "global.h"
#include "knife/message/canvas_cells.h"

#define FONT_BITMAP(font) (((const NNSG2dFontResource *)(font)->data)->bitmap)

// func_020c55e8 (0x020c55e8): draws one glyph on a canvas with linear layout, clipped to the canvas, cell by cell.
void func_020c55e8(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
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
            func_020c53b4(&info);
            cell += charBytes;
        }
        cell += rowSkip;
    }
}

// func_020c577c (0x020c577c): draws one glyph on a canvas with block layout, clipped to the canvas, cell by cell.
#pragma opt_lifetimes off
void func_020c577c(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, s32 x, s32 y, s32 color,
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
                    u32 cell = func_020c5180(cellX, top, widthCells, heightCells, shiftX, shiftY);
                    info.dst = bits + cell * charBytes;
                }
                info.x = pixelX;
                func_020c53b4(&info);
                cellX++;
                pixelX -= 8;
            }
            top++;
        }
    }
}
#pragma opt_lifetimes reset
