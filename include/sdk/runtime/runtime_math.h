#ifndef SDK_RUNTIME_RUNTIME_MATH_H
#define SDK_RUNTIME_RUNTIME_MATH_H

// Hand-written compiler runtime helpers (ARM assembly, AEABI-style register conventions).
#include "types.h"

extern "C" {
// Unsigned 64-bit division: r1:r0 / r3:r2. Quotient in r1:r0, remainder in r3:r2 (the second entry point,
// func_0200d90c, returns the remainder instead). Not callable from C; reached by compiler-generated code only.
void _ll_udiv(void);
// Branch targets inside neighbouring helpers (labels, no function of their own).
void func_0200d7c4(void);
void func_0200db5c(void);
// Double (r1:r0) to unsigned 64-bit integer (r1:r0), saturating: negative values give 0, too large or NaN give ~0.
void func_0200dd78(void);
}

#endif
