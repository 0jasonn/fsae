#include "sdk/gx/g2.h"
#include "sdk/fx/fx.h"

// the two fx16 values of one matrix row, as the affine registers take them
static inline u32 PackAffineRow(s16 a, s16 b) { return (u16)a | ((u16)b << 16); }

// G2x_SetBGyAffine_ (0x02013030): writes the affine parameters and the reference point of an affine or extended
// background. (centerX, centerY) is the centre of the transformation, (dispX, dispY) the scroll position.
void G2x_SetBGyAffine_(u32 reg, const MtxFx22 *mtx, s32 centerX, s32 centerY, s32 dispX, s32 dispY) {
    s32 y;
    s32 dy;
    s32 dx;
    s32 x;

    ((u32 *)reg)[0] = PackAffineRow(mtx->_00 >> 4, mtx->_01 >> 4);
    ((u32 *)reg)[1] = PackAffineRow(mtx->_10 >> 4, mtx->_11 >> 4);
    dx = dispX - centerX;
    dy = dispY - centerY;
    y = mtx->_10 * dx + mtx->_11 * dy;
    y += centerY << 12;
    x = mtx->_00 * dx + mtx->_01 * dy;
    x += centerX << 12;
    ((u32 *)reg)[2] = x >> 4;
    ((u32 *)reg)[3] = y >> 4;
}
