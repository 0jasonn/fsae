#ifndef SDK_MSL_MSL_MATH_H
#define SDK_MSL_MSL_MATH_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
// Returns 1 for NaN, 2 for infinity, 3 for zero, 4 for normal, and 5 for subnormal.
s32 Fp_Classify(f64 value);
f64 ldexp(f64 value, s32 shift);
f64 frexp(f64 value, s32 *exponent); // frexp
#ifdef __cplusplus
}
#endif

#endif
