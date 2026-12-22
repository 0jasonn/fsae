#ifndef SDK_RUNTIME_RUNTIME_MATH_H
#define SDK_RUNTIME_RUNTIME_MATH_H

// Hand-written compiler runtime helpers (ARM assembly, AEABI-style register conventions).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
// Unsigned 64-bit division: r1:r0 / r3:r2. Quotient in r1:r0, remainder in r3:r2 (the second entry point,
// func_0200d90c, returns the remainder instead). Not callable from C; reached by compiler-generated code only.
void _ll_udiv(void);
// Branch targets inside neighbouring helpers (labels, no function of their own).
void func_0200d7c4(void);
void func_0200db5c(void);
// Double (r1:r0) to unsigned 64-bit integer (r1:r0), saturating: negative values give 0, too large or NaN give ~0.
void func_0200dd78(void);
// Float (bits in r0) to unsigned 32-bit integer, saturating (src/sdk/runtime/runtime_float_to_u32.c).
u32 func_0200dd38(u32 value);
// Signed 64-bit division: r1:r0 / r3:r2, remainder at the symbol address, quotient from the second entry (+0x10).
void _ll_sdiv(void);
// Double-precision add and subtract (r1:r0 op r3:r2 -> r1:r0); each branches into the second instruction of the other
// (func_0200cb0c, func_0200ce3c: labels, no function of their own).
void _dadd(void);
void _dsub(void);
// Compiler-generated double multiply and equality helpers use r1:r0 and r3:r2 for operands.
// _dmul (src/sdk/runtime/runtime_dmul.c) returns a double in r1:r0; _deq returns its boolean in r0 and sets comparison flags.
// These declarations identify compiler entry points, not normal C-callable APIs.
void _dmul(void);
void _deq(void);
void func_0200cb0c(void);
void func_0200ce3c(void);
// 32-bit divide helpers: quotient in r0, remainder in r1 (src/sdk/runtime/runtime_div32.c).
s32 _s32_div_f(s32 a, s32 b); // runtime signed divide
u32 _u32_div_f(u32 a, u32 b); // runtime unsigned divide (func_0200db5c is its second instruction)
void _fp_init(void); // floating-point environment set-up, empty with software floating point (called by Entry)
#ifdef __cplusplus
}
#endif

#endif
