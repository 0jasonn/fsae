#ifndef ENGINE_RES_PLAYER_API_H
#define ENGINE_RES_PLAYER_API_H

// Functions defined in src/engine/res_player*.cpp.

#include "engine/entity.h"
#include "sdk/gx/gx_types.h"

typedef struct NNSG2dPaletteData {
    GXTexFmt fmt;
    BOOL bExtendedPlt;
    u32 szByte;
    void *pRawData;
} NNSG2dPaletteData;

typedef struct NNSG2dImagePaletteProxy {
    GXTexFmt fmt;
    BOOL bExtendedPlt;
    u32 baseAddrOfVram[3];
} NNSG2dImagePaletteProxy;

extern "C" {
void NNS_G2dLoadPalette(const NNSG2dPaletteData *res, u32 offset, u32 target, NNSG2dImagePaletteProxy *slot);
void ResDraw_Reset(u8 *draw);
void ResDraw_SetModeAndReset(u8 *draw, u32 mode);
void ResDraw_SetPos(u8 *draw, u32 x, u32 y);
void ResDraw_SetPriority(u8 *draw, u32 value);
void ResDraw_SetSize(u8 *draw, s32 width, s32 height);
void ResPlayer_AdvanceAndRefresh(void *player, s32 frames);
void ResPlayer_Refresh(u8 *player);
void ResPlayer_SetCursorTableAndRefresh(u8 *player, u8 *cursorTable);
void ResPlayer_Start(u8 *player, u8 *cursorTable, u8 *entryTable);
}

#endif
