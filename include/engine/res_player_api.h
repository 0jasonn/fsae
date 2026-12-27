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
void ResDraw_SetScale(ResDraw *draw, u32 x, u32 y);
void ResDraw_SetRotation(ResDraw *draw, u32 value);
void ResDraw_SetTranslation(ResDraw *draw, s32 width, s32 height);
void NNS_G2dTickCellAnimation(NNSG2dCellAnimation *player, s32 frames);
void NNS_G2dSetCellAnimationCurrentFrame(NNSG2dCellAnimation *player, s32 index);
void CellAnimation_Update(NNSG2dCellAnimation *player);
void NNS_G2dSetCellAnimationSequence(NNSG2dCellAnimation *player, ResAnimSequence *sequence);
void NNS_G2dInitCellAnimation(NNSG2dCellAnimation *player, ResAnimSequence *sequence, NNSG2dCellDataBank *cellBank);
}

#endif
