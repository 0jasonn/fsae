#include "knife/message/icon_canvas.h"

// Copies the pixels [srcX, endX) of one 4bpp tile row to dstX onwards and leaves the pixels alone where the source is 0.
static inline void copyRowNotZero(u8 *src, u8 *dst, u32 srcX, u32 dstX, s32 endX) {
    if (srcX < endX) {
        for (; srcX < endX; dstX++, srcX++) {
            u8 pixels = src[srcX >> 1];
            u32 old = dst[dstX >> 1];
            s32 color = (srcX & 1) ? (pixels >> 4) & 0xf : pixels & 0xf;
            if (color != 0) {
                if (dstX & 1) {
                    pixels = (old & 0xf) | (color << 4);
                } else {
                    pixels = (old & 0xf0) | color;
                }
                dst[dstX >> 1] = pixels;
            }
        }
    }
}

// CopyNotZero (0x020a0918): draws a 4bpp tile shifted right by leftCol pixels over two neighbouring tiles; colour 0 is
// transparent. The row offset and the size are not used.
void CopyNotZero(int leftCol, int rowOffset, u8 *srcTile, u8 *dstTile, u16 size) {
    u8 count = 8 - leftCol;
    for (u32 row = 0; row < 8; row++) {
        copyRowNotZero(&srcTile[row * 4], &dstTile[row * 4], 0, leftCol, count);
    }
    if (leftCol != 0) {
        u8 *nextTile = dstTile + 0x20;
        for (u32 row = 0; row < 8; row++) {
            copyRowNotZero(&srcTile[row * 4], &nextTile[row * 4], (u8)(8 - leftCol), 0, 8);
        }
    }
}

// IconToCanvas (0x020a0a18), plain name from the debug build: draws a 16x16 icon (four 8x8 tiles, 0x20 bytes each, in the
// order top left, top right, bottom left, bottom right) into the canvas at (x, y), merging only the nonzero pixels
void IconToCanvas(u8 *icon, const NNSG2dCharCanvas *canvas, int x, int y) {
    int outX;
    int outY;
    u8 *base;

    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x40, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x20, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x60, base, 0x20);
    }
}
