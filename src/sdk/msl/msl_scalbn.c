#include "sdk/msl/msl_math.h"
#include "engine/fp_sign_api.h"

// Returns value times 2 to the power shift, by changing the exponent bits; handles zero, infinity, subnormals, overflow
// and underflow.
f64 ldexp(f64 value, s32 shift) {
    typedef union F64Words { f64 d; struct { u32 lo, hi; } words; } F64Words;
    if (Fp_Classify(value) <= 2 || value == 0.0) return value;
    u32 lo = ((F64Words *)&value)->words.lo;
    s32 exponent = (s32)(((F64Words *)&value)->words.hi & 0x7ff00000) >> 20;
    if (exponent == 0) {
        if ((lo | (((F64Words *)&value)->words.hi & 0x7fffffff)) == 0) return value;
        value *= 18014398509481984.0;
        exponent = ((s32)(((F64Words *)&value)->words.hi & 0x7ff00000) >> 20) - 54;
        if (shift < -50000) return value * 1.0e-300;
    }
    if (exponent == 0x7ff) return value + value;
    exponent += shift;
    if (exponent > 0x7fe) return 1.0e300 * Fp_CopySign(1.0e300, value);
    if (exponent > 0) {
        ((F64Words *)&value)->words.hi = (((F64Words *)&value)->words.hi & 0x800fffff) | ((u32)exponent << 20);
        return value;
    }
    if (exponent <= -54) {
        if (shift > 50000) return 1.0e300 * Fp_CopySign(1.0e300, value);
        return 1.0e-300 * Fp_CopySign(1.0e-300, value);
    }
    exponent += 54;
    ((F64Words *)&value)->words.hi = (((F64Words *)&value)->words.hi & 0x800fffff) | ((u32)exponent << 20);
    return value * 5.55111512312578270212e-17;
}
