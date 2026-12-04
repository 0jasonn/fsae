#include "global.h"
#include "types.h"
#include "sdk/fx/fx.h"

// Distance between two 20.12 fixed-point points, using the hardware square-root unit (64-bit mode) on the squared
// distance shifted left by 2; the result is halved and rounded.
s32 VEC_Distance(const VecFx32 *a, const VecFx32 *b) {
    s32 dx = a->x - b->x;
    s32 dy = a->y - b->y;
    s32 dz = a->z - b->z;
    volatile u16 *sqrtCnt = (volatile u16 *)0x40002b0;
    s64 sum = (s64)dx * dx;

    sum += (s64)dy * dy;
    sum += (s64)dz * dz;
    sum <<= 2;
    *sqrtCnt = 1;
    *(volatile u64 *)0x40002b8 = (u64)sum;
    while ((*sqrtCnt & 0x8000) != 0) {
    }
    return (*(volatile s32 *)0x40002b4 + 1) >> 1;
}
