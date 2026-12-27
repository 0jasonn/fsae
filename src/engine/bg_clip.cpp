#include "engine/functions.h"
#include "global.h"
#include "engine/bg_load.h"

extern "C" void BgRect_ClipCopy(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, s32 dstX, s32 dstY, s32 dstWidth,
                                s32 dstHeight, s32 width, s32 height);
// Copies width x height tiles of the BG load block to the destination, clipped to both; screenFormat picks
// BgRect_CopyText, BgRect_Copy8 or BgRect_Copy16. (Provisional name.)
void BgRect_ClipCopy(u8 *dstVram, NNSG2dScreenData *src, s32 srcX, s32 srcY, s32 dstX, s32 dstY, s32 dstWidth,
                         s32 dstHeight, s32 width, s32 height) {
    if (dstX < 0) {
        dstX = -dstX;
        srcX += dstX;
        width -= dstX;
        dstX = 0;
    }
    if (dstY < 0) {
        dstY = -dstY;
        srcY += dstY;
        height -= dstY;
        dstY = 0;
    }
    if (dstX + width > dstWidth) {
        width -= dstX + width - dstWidth;
    }
    if (dstY + height > dstHeight) {
        height -= dstY + height - dstHeight;
    }
    if (srcX < 0) {
        srcX = -srcX;
        dstX += srcX;
        width -= srcX;
        srcX = 0;
    }
    if (srcY < 0) {
        srcY = -srcY;
        dstY += srcY;
        height -= srcY;
        srcY = 0;
    }
    if (srcX + width > (s32)((u32)src->screenWidth >> 3)) {
        width -= srcX + width - (s32)((u32)src->screenWidth >> 3);
    }
    if (srcY + height > (s32)((u32)src->screenHeight >> 3)) {
        height -= srcY + height - (s32)((u32)src->screenHeight >> 3);
    }
    if (width <= 0 || height <= 0) {
        return;
    }
    switch (src->screenFormat) {
    case 0:
        BgRect_CopyText(dstVram, src, srcX, srcY, dstX, dstY, dstWidth, dstHeight, width, height);
        break;
    case 1:
        BgRect_Copy8(dstVram, src, srcX, srcY, dstX, dstY, dstWidth, width, height);
        break;
    case 2:
        BgRect_Copy16((u16 *)dstVram, src, srcX, srcY, dstX, dstY, dstWidth, width, height);
        break;
    }
}
