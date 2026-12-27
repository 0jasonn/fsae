#include "types.h"
#include "sdk/fx/fx.h"

// MTX_Rot22_ of the SDK: writes a 2x2 rotation matrix from the sine and cosine. Thumb code built at optimization
// level 1 (the higher levels move the first store behind the second).

// Writes the 2x2 rotation matrix for the given sine and cosine.
#pragma thumb on
#pragma optimization_level 1
void MTX_Rot22_(s32 *mtx, s32 sin, s32 cos) {
    mtx[0] = cos;
    mtx[1] = sin;
    mtx[2] = -sin;
    mtx[3] = cos;
}
