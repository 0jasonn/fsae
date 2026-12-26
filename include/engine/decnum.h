#ifndef ENGINE_DECNUM_H
#define ENGINE_DECNUM_H

// Decimal digit string used by the float formatting code.
#include "types.h"

typedef struct DecNum {
    u16 unk_00;
    s16 exponent;      // 0x02
    u8 count;          // 0x04: number of digits
    u8 digits[0x21];   // 0x05: digits, most significant first (0x26 bytes in all)
} DecNum;

// Formatting options: only the signed precision at +0x02 is recovered here.
typedef struct DecNumFormat {
    u8 unk_00[2];
    s16 precision;
} DecNumFormat;

// Decimal digit strings for powers of two.
extern const u8 data_020df9cc[];
extern const u8 data_020df9fc[];
extern const u8 data_020dfa24[];
extern const u8 data_020dfa3c[];
extern const u8 data_020dfa4c[];
extern const u8 data_020dfa54[];
extern const u8 data_020dfa5c[];
extern const u8 data_020dfa64[];
extern const u8 data_020dfa6c[];
extern const u8 data_020dfa70[];
extern const u8 data_020dfa74[];
extern const u8 data_020dfa78[];
extern const u8 data_020dfa7c[];
extern const u8 data_020dfa80[];
extern const u8 data_020dfa84[];
extern const u8 data_020dfa88[];
extern const u8 data_020dfa8c[];
extern const u8 data_020dfa90[];
extern const u8 data_020dfa94[];
extern const u8 data_020dfa98[];
extern const u8 data_020dfa9c[];

#ifdef __cplusplus
extern "C" {
#endif
void DecNum_FromString(DecNum *self, const u8 *text, s32 exponent);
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
