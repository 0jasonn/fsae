#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/fp_sign_api.h"

// Returns x with the sign of y.
f64 Fp_CopySign(f64 x, f64 y) {
    *((u32 *)&x + 1) = (*((u32 *)&x + 1) & 0x7fffffff) | (*((u32 *)&y + 1) & 0x80000000);
    return x;
}

// Returns x with its sign bit cleared.
f64 Fp_Abs(f64 x) {
    u32 *xhi = (u32 *)&x + 1;

    *xhi &= 0x7fffffff;
    return x;
}
