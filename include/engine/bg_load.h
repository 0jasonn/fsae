#ifndef ENGINE_BG_LOAD_H
#define ENGINE_BG_LOAD_H

#include "global.h"

// Header of the BG load block passed to the BG loaders (provisional layout from the code that reads it):
// +0x00 width in pixels (the row stride of a copied rectangle is width >> 3 elements),
// +0x02 height in pixels, +0x04 and +0x06 flags read by the palette selection,
// +0x08 size in bytes of the data, +0x0c the data itself.
typedef struct BgLoadInfo {
    u16 widthPx;
    u16 heightPx;
    u16 flag04;
    u16 flag06;
    u32 dataSize;
} BgLoadInfo;

extern "C" {
// Rectangle copies of BgRect_ClipCopy, one per BG format (func_020c491c is not decompiled yet).
void func_020c491c(u8 *dstVram, BgLoadInfo *src, s32 srcX, s32 srcY, s32 dstX, s32 dstY, s32 dstWidth,
    s32 dstHeight, s32 width, s32 height);
void BgRect_Copy8(u8 *dstVram, BgLoadInfo *src, s32 srcX, s32 srcY, int dstX, int dstY, int dstWidth,
    s32 width, s32 height);
void BgRect_Copy16(u16 *dstBase, BgLoadInfo *src, u32 srcOffset, s32 srcRow, u32 dstX, u32 dstY, u32 dstPitch,
    u32 copyCount, s32 rowCount);
}

#endif
