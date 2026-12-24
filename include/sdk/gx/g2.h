#ifndef SDK_GX_G2_H
#define SDK_GX_G2_H

// TwlSDK G2 background helpers: screen and character base addresses of the backgrounds, blend registers.
#include "types.h"
#include "sdk/fx/fx.h"

#ifdef __cplusplus
extern "C" {
#endif
void *G2_GetBG0ScrPtr(void);
void *G2S_GetBG0ScrPtr(void);
void *G2_GetBG1ScrPtr(void);
void *G2S_GetBG1ScrPtr(void);
void *G2_GetBG2ScrPtr(void); // BG2 / BG3: depend on the BG mode, 0 for mode 6
void *G2S_GetBG2ScrPtr(void);
void *G2_GetBG3ScrPtr(void);
void *G2S_GetBG3ScrPtr(void);
void *G2_GetBG0CharPtr(void);
void *G2S_GetBG0CharPtr(void);
void *G2_GetBG1CharPtr(void);
void *G2S_GetBG1CharPtr(void);
void *G2_GetBG2CharPtr(void);  // 0 when BG2 is an extended / bitmap layer
void *G2S_GetBG2CharPtr(void); // 0 when BG2 is an extended / bitmap layer
void *G2_GetBG3CharPtr(void);  // 0 when BG3 is an extended / bitmap layer
void *G2S_GetBG3CharPtr(void);
// Affine parameters and reference point of an affine or extended background (registers at reg)
void G2x_SetBGyAffine_(u32 reg, const MtxFx22 *mtx, s32 centerX, s32 centerY, s32 dispX, s32 dispY);
void G2x_SetBlendAlpha_(void *reg, s32 plane1, s32 plane2, s32 ev1, s32 ev2);
void G2x_SetBlendBrightness_(u32 reg, s32 plane, s32 brightness);
#ifdef __cplusplus
}
#endif

#endif
