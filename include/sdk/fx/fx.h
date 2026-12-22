#ifndef SDK_FX_FX_H
#define SDK_FX_FX_H

// TwlSDK FX library: fixed point vectors and matrices (20.12 format) and the square root unit.
#include "types.h"

typedef struct VecFx32 {
    s32 x;
    s32 y;
    s32 z;
} VecFx32;

typedef struct MtxFx22 {
    s32 _00;
    s32 _01;
    s32 _10;
    s32 _11;
} MtxFx22;

#ifdef __cplusplus
extern "C" {
#endif
s32 FX_Sqrt(s32 value);
s32 FX_GetSqrtResult(void);
void VEC_Add(const VecFx32 *a, const VecFx32 *b, VecFx32 *ab);
void MTX_Identity22_(MtxFx22 *mtx);
void MTX_Rot22_(s32 *mtx, s32 sin, s32 cos); // 0x02012ad0, thumb: 2x2 rotation matrix
void MTX_ScaleApply22(const s32 *src, s32 *dst, s32 scaleX, s32 scaleY); // 0x02012adc

s32 VEC_Distance(const VecFx32 *a, const VecFx32 *b);
#ifdef __cplusplus
}
#endif

#endif
