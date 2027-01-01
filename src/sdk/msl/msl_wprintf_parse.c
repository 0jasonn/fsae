#include "sdk/msl/msl_printf.h"

static inline s32 isWideDigit(u32 c) {
    return c >= 0x80 ? 0 : __wctype_mapC[c] & CT_DIGIT;
}

// Parses one wide-character printf conversion at fmt (flags, width, precision, length modifier, conversion) into
// format, taking '*' values from arg. Returns the position after it; conversionChar is 0xffff if invalid.
const u16 *wparse_format(const u16 *fmt, u8 **arg, WPrintFormat *format) {
    WPrintFormat f;
    const u16 *s = fmt;
    s32 c;
    s32 flagFound;

    f.justification = MSL_RIGHT_JUSTIFY;
    f.signOptions = MSL_SIGN_ONLY_MINUS;
    f.precisionSpecified = 0;
    f.alternateForm = 0;
    f.argumentOptions = MSL_ARG_NORMAL;
    f.fieldWidth = 0;
    f.precision = 0;
    s++;
    c = *s;
    if (c == '%') {
        f.conversionChar = c;
        *format = f;
        return s + 1;
    }
    for (;;) {
        flagFound = 1;
        switch (c) {
        case '-':
            f.justification = MSL_LEFT_JUSTIFY;
            break;
        case '+':
            f.signOptions = MSL_SIGN_ALWAYS;
            break;
        case ' ':
            if (f.signOptions != MSL_SIGN_ALWAYS) {
                f.signOptions = MSL_SIGN_SPACE;
            }
            break;
        case '#':
            f.alternateForm = 1;
            break;
        case '0':
            if (f.justification != MSL_LEFT_JUSTIFY) {
                f.justification = MSL_ZERO_FILL;
            }
            break;
        default:
            flagFound = 0;
            break;
        }
        if (flagFound) {
            s++;
            c = *s;
        } else {
            break;
        }
    }
    if (c == '*') {
        *arg += 4;
        f.fieldWidth = *(s32 *)(*arg - 4);
        s++;
        c = *s;
        if (f.fieldWidth < 0) {
            f.justification = MSL_LEFT_JUSTIFY;
            f.fieldWidth = -f.fieldWidth;
        }
    } else {
        while (isWideDigit(c)) {
            f.fieldWidth = f.fieldWidth * 10 + (c - '0');
            s++;
            c = *s;
        }
    }
    if (f.fieldWidth > 509) {
        f.conversionChar = 0xffff;
        *format = f;
        return s + 1;
    }
    if (c == '.') {
        s++;
        c = *s;
        f.precisionSpecified = 1;
        if (c == '*') {
            *arg += 4;
            f.precision = *(s32 *)(*arg - 4);
            s++;
            c = *s;
            if (f.precision < 0) {
                f.precisionSpecified = 0;
            }
        } else {
            while (isWideDigit(c)) {
                f.precision = f.precision * 10 + (c - '0');
                s++;
                c = *s;
            }
        }
    }
    flagFound = 1;
    switch (c) {
    case 'h':
        f.argumentOptions = MSL_ARG_SHORT;
        if (s[1] == 'h') {
            f.argumentOptions = MSL_ARG_CHAR;
            s++;
            c = *s;
        }
        break;
    case 'l':
        f.argumentOptions = MSL_ARG_LONG;
        if (s[1] == 'l') {
            f.argumentOptions = MSL_ARG_LONG_LONG;
            s++;
            c = *s;
        }
        break;
    case 'L':
        f.argumentOptions = MSL_ARG_LONG_DOUBLE;
        break;
    case 'j':
        f.argumentOptions = MSL_ARG_INTMAX;
        break;
    case 't':
        f.argumentOptions = MSL_ARG_PTRDIFF;
        break;
    case 'z':
        f.argumentOptions = MSL_ARG_SIZE_T;
        break;
    default:
        flagFound = 0;
        break;
    }
    if (flagFound) {
        s++;
        c = *s;
    }
    f.conversionChar = c;
    switch (c) {
    case 'd':
    case 'i':
    case 'u':
    case 'o':
    case 'x':
    case 'X':
        if (f.argumentOptions == MSL_ARG_LONG_DOUBLE) {
            f.argumentOptions = MSL_ARG_LONG_LONG;
        }
        if (!f.precisionSpecified) {
            f.precision = 1;
        } else if (f.justification == MSL_ZERO_FILL) {
            f.justification = MSL_RIGHT_JUSTIFY;
        }
        break;
    case 'f':
    case 'F':
        if (f.argumentOptions == MSL_ARG_SHORT || f.argumentOptions == MSL_ARG_INTMAX ||
            f.argumentOptions == MSL_ARG_SIZE_T || f.argumentOptions == MSL_ARG_PTRDIFF ||
            f.argumentOptions == MSL_ARG_LONG_LONG) {
            f.conversionChar = 0xffff;
            break;
        }
        if (!f.precisionSpecified) {
            f.precision = 6;
        }
        break;
    case 'a':
    case 'A':
        if (!f.precisionSpecified) {
            f.precision = 13;
        }
        if (f.argumentOptions == MSL_ARG_SHORT || f.argumentOptions == MSL_ARG_INTMAX ||
            f.argumentOptions == MSL_ARG_SIZE_T || f.argumentOptions == MSL_ARG_PTRDIFF ||
            f.argumentOptions == MSL_ARG_LONG_LONG || f.argumentOptions == MSL_ARG_CHAR) {
            f.conversionChar = 0xffff;
        }
        break;
    case 'g':
    case 'G':
        if (f.precision == 0) {
            f.precision = 1;
        }
    case 'e':
    case 'E':
        if (f.argumentOptions == MSL_ARG_SHORT || f.argumentOptions == MSL_ARG_CHAR ||
            f.argumentOptions == MSL_ARG_INTMAX || f.argumentOptions == MSL_ARG_SIZE_T ||
            f.argumentOptions == MSL_ARG_PTRDIFF || f.argumentOptions == MSL_ARG_LONG_LONG) {
            f.conversionChar = 0xffff;
            break;
        }
        if (!f.precisionSpecified) {
            f.precision = 6;
        }
        break;
    case 'p':
        f.argumentOptions = MSL_ARG_LONG;
        f.alternateForm = 1;
        f.conversionChar = 'x';
        f.precision = 8;
        break;
    case 'c':
        if (f.argumentOptions == MSL_ARG_LONG) {
            f.argumentOptions = MSL_ARG_WIDE_CHAR;
        } else if (f.precisionSpecified || f.argumentOptions != MSL_ARG_NORMAL) {
            f.conversionChar = 0xffff;
        }
        break;
    case 's':
        if (f.argumentOptions == MSL_ARG_LONG) {
            f.argumentOptions = MSL_ARG_WIDE_CHAR;
        } else if (f.argumentOptions != MSL_ARG_NORMAL) {
            f.conversionChar = 0xffff;
        }
        break;
    case 'n':
        if (f.argumentOptions == MSL_ARG_LONG_DOUBLE) {
            f.argumentOptions = MSL_ARG_LONG_LONG;
        }
        break;
    default:
        f.conversionChar = 0xffff;
        break;
    }
    *format = f;
    return s + 1;
}
