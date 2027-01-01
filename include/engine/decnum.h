#ifndef ENGINE_DECNUM_H
#define ENGINE_DECNUM_H

// Decimal digit string used by the float formatting code.
#include "types.h"

typedef struct DecNum {
    u16 sign;
    s16 exponent;      // 0x02
    u8 count;          // 0x04: number of digits
    u8 digits[0x21];   // 0x05: digits, most significant first (0x26 bytes in all)
} DecNum;

// Formatting options: only the signed precision at +0x02 is recovered here.
typedef struct DecNumFormat {
    u8 unk_00[2];
    s16 precision;
} DecNumFormat;

#ifdef __cplusplus
extern "C" {
#endif
void DecNum_FromString(DecNum *self, const char *text, s32 exponent);
void DecNum_FromU64(DecNum *self, u64 value);
void DecNum_FromDouble(DecNum *out, f64 value);
void DecNum_Multiply(DecNum *result, const DecNum *x, const DecNum *y);
void DecNum_TwoExp(DecNum *out, s32 exponent);
void DecNum_Format(const DecNumFormat *format, f64 value, DecNum *out);
s32 DecNum_RoundDir(DecNum *self, s32 keep);
void DecNum_Increment(DecNum *self, s32 keep);
void DecNum_Truncate(DecNum *self, s32 keep);
void DecNum_RoundDigits(DecNum *self, s32 keep);
void DecNum_RoundDigits2(DecNum *self, s32 keep);
#ifdef __cplusplus
}
#endif

#endif
