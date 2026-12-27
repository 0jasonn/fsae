#ifndef ENGINE_RES_PLAYER_API_H
#define ENGINE_RES_PLAYER_API_H

// Functions defined in src/engine/res_player*.cpp.

#include "engine/entity.h"
#include "sdk/gx/gx_types.h"
#include "engine/nns_g2d.h"
#include "engine/res_anim.h"

extern "C" {
void NNS_G2dLoadPalette(const NNSG2dPaletteData *res, u32 offset, u32 target, NNSG2dImagePaletteProxy *slot);
void ResDraw_Reset(ResDraw *draw);
void ResDraw_SetModeAndReset(ResDraw *draw, u32 mode);
void ResDraw_SetPos(ResDraw *draw, u32 x, u32 y);
void ResDraw_SetPriority(ResDraw *draw, u32 value);
void ResDraw_SetSize(ResDraw *draw, s32 width, s32 height);
void ResPlayer_AdvanceAndRefresh(NNSG2dCellAnimation *player, s32 frames);
void ResPlayer_SeekAndRefresh(NNSG2dCellAnimation *player, s32 index);
void ResPlayer_Refresh(NNSG2dCellAnimation *player);
void ResPlayer_SetCursorTableAndRefresh(NNSG2dCellAnimation *player, ResAnimSequence *sequence);
void ResPlayer_Start(NNSG2dCellAnimation *player, ResAnimSequence *sequence, NNSG2dCellDataBank *cellBank);
}

#endif
