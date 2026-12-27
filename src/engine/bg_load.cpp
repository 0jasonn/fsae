#include "engine/functions.h"
#include "global.h"
#include "engine/bg_load.h"
#include "sdk/mi/mi_memory.h"

extern "C" void BgChar_Load(s32 screen, void *charData, void *rect);
extern "C" void BgScreen_Load(s32 screen, NNSG2dScreenData *info);

// Index of the screen entry of tile (x, y) in a tiled BG map of width x height tiles, which is stored as 32 x 32 tile
// screen blocks; the blocks of the last column and row are only as large as what is left of the map.
static inline s32 BgScreenIndex(int x, int width, int y, int height) {
    const int xBlock = x / 32;
    const int yBlock = y / 32;
    const int xChar = x % 32;
    const int yChar = y % 32;
    const int lastX = width / 32;
    const int lastY = height / 32;
    const int blockW = (xBlock == lastX) ? width % 32 : 32;
    const int blockH = (yBlock == lastY) ? height % 32 : 32;

    return xBlock * (blockH * 32) + yBlock * (width * 32) + blockW * yChar + xChar;
}

// BgRect_CopyText (0x020c491c): copies a width x height rectangle of screen entries from the map of the BG load block to
// the map in dstVram, entry by entry, for maps made of several screen blocks.
// The name BgRect_CopyText is provisional.
void BgRect_CopyText(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, s32 dstX, s32 dstY, s32 dstWidth,
    s32 dstHeight, s32 width, s32 height) {
    s32 yEnd = srcY + height;
    const u16 *srcData = (const u16 *)src->rawData;
    s32 dy;
    s32 sy;
    s32 xEnd = srcX + width;
    s32 srcW = (u32)src->screenWidth >> 3;
    s32 srcH = (u32)src->screenHeight >> 3;

    for (sy = srcY, dy = dstY; sy < yEnd; sy++, dy++) {
        s32 x = srcX;
        s32 dx = dstX;

        while (x < xEnd) {
            const u16 *p = &srcData[BgScreenIndex(x, srcW, sy, srcH)];
            ((u16 *)dstVram)[BgScreenIndex(dx, dstWidth, dy, dstHeight)] = *p;
            x++;
            dx++;
        }
    }
}

// BgRect_Copy8 (provisional name): copies height rows of width bytes from the BG load block into dstVram. Source rows
// are widthPx >> 3 bytes apart and destination rows are dstWidth bytes apart; the copy starts at (dstX, dstY) in the
// destination and at (srcX, srcY) in the source.
void BgRect_Copy8(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, int dstX, int dstY, int dstWidth, s32 width,
                   s32 height) {
    u32 stride;
    s32 row;
    s32 endRow;
    u32 dstOffset;
    u32 srcOffset;
    u8 *srcPtr;
    u8 *dstPtr;
    u32 copyBytes;

    stride = src->screenWidth;
    dstOffset = dstY * dstWidth + dstX;
    row = srcY;
    stride >>= 3;
    srcOffset = row * stride + srcX;
    endRow = row + height;
    copyBytes = width;
    srcPtr = (u8 *)src->rawData + srcOffset;
    dstPtr = dstVram + dstOffset;
    for (; row < endRow; row++) {
        MI_CpuCopy8(srcPtr, dstPtr, copyBytes);
        srcPtr += stride;
        dstPtr += dstWidth;
    }
}

// BgRect_Copy16 (provisional name): copies rowCount rows of copyCount halfwords from the BG load block into dstBase. Source
// rows are widthPx >> 3 halfwords apart and destination rows are dstPitch halfwords apart; the copy starts at (dstX, dstY)
// in the destination and at row srcRow of the source.
void BgRect_Copy16(u16 *dstBase, NNSG2dScreenData *src, u32 srcOffset, s32 srcRow, u32 dstX, u32 dstY, u32 dstPitch,
                       u32 copyCount, s32 rowCount) {
    u32 stride;
    s32 row;
    s32 endRow;
    u32 dstOffset;
    u32 copyBytes;
    u16 *srcPtr;
    u16 *dstPtr;

    stride = src->screenWidth;
    dstOffset = dstY * dstPitch + dstX;
    row = srcRow;
    stride >>= 3;
    srcOffset += row * stride;
    copyBytes = copyCount << 1;
    endRow = row + rowCount;
    srcPtr = (u16 *)src->rawData + srcOffset;
    dstPtr = dstBase + dstOffset;
    for (; row < endRow; row++) {
        MIi_CpuCopy16(srcPtr, dstPtr, copyBytes);
        srcPtr += stride;
        dstPtr += dstPitch;
    }
}

// BgLoad_Resources (provisional name): loads the palette when both the palette and the load block are given, the character
// data when charData is given, and the BG screen when the load block is given.
extern "C" void BgLoad_Resources(s32 screen, NNSG2dScreenData *info, void *charData, u8 *palette, void *rect, u8 *loadTable);
void BgLoad_Resources(s32 screen, NNSG2dScreenData *info, void *charData, u8 *palette, void *rect, u8 *loadTable) {
    if (palette != NULL && info != NULL) {
        BgPalette_LoadAuto(screen, palette, (u8 *)info, loadTable);
    }
    if (charData != NULL) {
        BgChar_Load(screen, charData, rect);
    }
    if (info != NULL) {
        BgScreen_Load(screen, info);
    }
}
