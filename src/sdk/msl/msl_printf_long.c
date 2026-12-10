#include "sdk/msl/msl_printf.h"

// Converts a signed or unsigned long to digits (MSL long2str): the string is
// built backwards from end, with the precision, zero fill, 0 / 0x prefix and sign applied. Returns 0 when the result
// would exceed 509 characters.
// Note: the ROM compares the sign extension against 0x80000000 (the test is effectively always true).
u8 *long2str(s32 num, u8 *end, PrintFormat format) {
    u32 unsignedNum = num;
    u32 base;
    u8 *p;
    s32 digits;
    s32 minus = 0;
    s32 digit;

    p = end;
    p--;
    *p = 0;
    digits = 0;
    if (num == 0 && format.precision == 0 && !(format.alternateForm && format.conversionChar == 'o')) {
        return p;
    }
    switch (format.conversionChar) {
    case 'd':
    case 'i':
        base = 10;
        if (num < 0) {
            if (num != 0x8000000000000000LL) {
                unsignedNum = -num;
            }
            minus = 1;
        }
        break;
    case 'o':
        base = 8;
        format.signOptions = MSL_SIGN_ONLY_MINUS;
        break;
    case 'u':
        base = 10;
        format.signOptions = MSL_SIGN_ONLY_MINUS;
        break;
    case 'x':
    case 'X':
        base = 16;
        format.signOptions = MSL_SIGN_ONLY_MINUS;
        break;
    }
    do {
        digit = unsignedNum % base;
        unsignedNum = unsignedNum / base;
        if (digit < 10) {
            digit += '0';
        } else if (format.conversionChar == 'x') {
            digit += 'a' - 10;
        } else {
            digit += 'A' - 10;
        }
        p--;
        *p = digit;
        digits++;
    } while (unsignedNum != 0);
    if (base == 8 && format.alternateForm && *p != '0') {
        p--;
        *p = '0';
        digits++;
    }
    if (format.justification == MSL_ZERO_FILL) {
        format.precision = format.fieldWidth;
        if (minus || format.signOptions != MSL_SIGN_ONLY_MINUS) {
            format.precision--;
        }
        if (base == 16 && format.alternateForm) {
            format.precision -= 2;
        }
    }
    if (end - p + format.precision > 509) {
        return 0;
    }
    while (digits < format.precision) {
        p--;
        *p = '0';
        digits++;
    }
    if (base == 16 && format.alternateForm) {
        p--;
        *p = format.conversionChar;
        p--;
        *p = '0';
    }
    if (minus) {
        p--;
        *p = '-';
    } else if (format.signOptions == MSL_SIGN_ALWAYS) {
        p--;
        *p = '+';
    } else if (format.signOptions == MSL_SIGN_SPACE) {
        p--;
        *p = ' ';
    }
    return p;
}
