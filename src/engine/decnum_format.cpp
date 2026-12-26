#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/decnum.h"
#include "engine/bits_api.h"
#include "sdk/msl/msl_math.h"

// DecNum_FromDouble (0x0200ab78, provisional name): MSL's __num2dec_internal, the exact decimal digits of a double: the sign, then the
// integer fraction times a power of two. NaN and infinity give the single digit 'N' or 'I', zero gives 0.
void DecNum_FromDouble(DecNum *out, f64 value) {
    DecNum integer;
    DecNum power;
    s32 binaryExponent;
    union {
        f64 value;
        u64 bits;
    } fraction;
    u8 sign;
    s32 shift;
    u64 significand;

    sign = Fp_SignBit(value) != 0 ? 1 : 0;
    if (value == 0.0) {
        *(u8 *)out = sign;
        out->exponent = 0;
        out->count = 1;
        out->digits[0] = 0;
        return;
    }
    if (Fp_Classify(value) <= 2) {
        *(u8 *)out = sign;
        out->exponent = 0;
        out->count = 1;
        out->digits[0] = Fp_Classify(value) == 1 ? 'N' : 'I';
        return;
    }
    if (sign) {
        value = 0.0 - value;
    }
    value = func_0200adec(value, &binaryExponent);
    fraction.value = value;
    significand = fraction.bits | 0x10000000000000ULL;
    shift = 53 - Bits_PopCount64((significand & (0 - significand)) - 1);
    DecNum_TwoExp(&power, binaryExponent - shift);
    DecNum_FromU64(&integer, (u64)func_0200aeac(value, shift));
    DecNum_Multiply(out, &integer, &power);
    *(u8 *)out = sign;
}

// Convert, round to the requested precision, then encode the digits as characters.
// The name DecNum_Format is provisional.
extern "C" void DecNum_Format(const DecNumFormat *format, f64 value, DecNum *out) {
    s32 precision = format->precision;
    s32 i;

    DecNum_FromDouble(out, value);
    if (out->digits[0] > 9) {
        return;
    }
    if (precision > 0x20) {
        precision = 0x20;
    }
    DecNum_Truncate(out, precision);
    while (out->count < precision) {
        out->digits[out->count++] = 0;
    }
    out->exponent -= (s16)(out->count - 1);
    i = 0;
    if ((s32)out->count <= 0) {
        return;
    }
    do {
        out->digits[i] += 0x30;
        i++;
    } while (i < out->count);
}
