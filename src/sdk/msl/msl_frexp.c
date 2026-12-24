#include "sdk/msl/msl_math.h"
#include "types.h"

#define __HI(x) (*(1 + (s32 *)&x))
#define __LO(x) (*(s32 *)&x)

// func_0200adec (0x0200adec): frexp (fdlibm), splits x into a mantissa in [0.5, 1) and a power of two
f64 func_0200adec(f64 x, s32 *exponent) {
    s32 hx, ix, lx;

    hx = __HI(x);
    ix = 0x7fffffff & hx;
    lx = __LO(x);
    *exponent = 0;
    if (ix >= 0x7ff00000 || ((ix | lx) == 0)) {
        return x; // 0, inf, nan
    }
    if (ix < 0x00100000) { // subnormal
        x *= 18014398509481984.0; // 2^54
        hx = __HI(x);
        ix = hx & 0x7fffffff;
        *exponent = -54;
    }
    *exponent += (ix >> 20) - 1022;
    hx = (hx & 0x800fffff) | 0x3fe00000;
    __HI(x) = hx;
    return x;
}
