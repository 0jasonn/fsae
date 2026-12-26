#ifndef ENGINE_BG_LOAD_H
#define ENGINE_BG_LOAD_H

#include "global.h"
#include "engine/nns_g2d.h"

extern "C" {
// Rectangle copies of BgRect_ClipCopy, one per BG format.
void BgRect_CopyText(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, s32 dstX, s32 dstY, s32 dstWidth,
    s32 dstHeight, s32 width, s32 height);
void BgRect_Copy8(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, int dstX, int dstY, int dstWidth,
    s32 width, s32 height);
void BgRect_Copy16(u16 *dstBase, NNSG2dScreenData *src, u32 srcOffset, s32 srcRow, u32 dstX, u32 dstY, u32 dstPitch,
    u32 copyCount, s32 rowCount);
}

#endif
