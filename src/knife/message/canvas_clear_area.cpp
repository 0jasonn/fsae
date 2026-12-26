#include "global.h"
#include "types.h"
#include "knife/message/canvas_cells.h"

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
