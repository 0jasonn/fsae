#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "global.h"
#include "knife/message/knife_canvas.h"

// Functions in this file (original names from the debug build):
//   ClearChar (0x0209fcfc), Knife_ClearAreaLine (0x0209fe2c), Knife_ClearContinuous (0x0209ffb8); NNSi_G2dBitReaderRead (0x0209ffec) is parked in scratch/agentE/nonmatching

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
