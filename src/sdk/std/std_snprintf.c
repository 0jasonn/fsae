#include "global.h"
#include "types.h"
#include "sdk/std/std_snprintf_api.h"

// func_0201dc94(dst, size, format, ...) (0x0201dc94; keeps its dsd name, rec_format.cpp calls it): variadic wrapper of
// STD_TVSNPrintf. The variadic arguments follow format in the caller's stack words.

s32 func_0201dc94(void *dst, s32 size, const u8 *format, ...) {
    return STD_TVSNPrintf((char *)dst, size, (const char *)format, (u8 *)(((u32)&format) & ~3) + 4);
}

#define ARG_NEXT(type) (*(type *)((args += sizeof(type)) - sizeof(type)))

#define FLAG_BLANK 0x1
#define FLAG_PLUS 0x2
#define FLAG_ALT 0x4
#define FLAG_LEFT 0x8
#define FLAG_ZERO 0x10
#define FLAG_LONG 0x20
#define FLAG_SHORT 0x40
#define FLAG_LONGLONG 0x80
#define FLAG_CHAR 0x100
#define FLAG_UNSIGNED 0x1000

// STD_TVSNPrintf(dst, size, fmt, args) (0x0201dcbc): formats into dst, writing at most size bytes with the terminator,
// and returns the length the full text would have. Shift-JIS lead bytes are copied with their second byte.
s32 STD_TVSNPrintf(char *dst, u32 size, const char *fmt, void *argsIn) {
    u8 *args = (u8 *)argsIn;
    char prefix[2];
    char digits[24];
    struct { StdStringSink sink; char *start; } ctx;
    s32 len;
    s32 left;
    s32 digitCount;
    s32 prefixLength;
    s32 radix;
    s32 flags;
    const char *spec;
    const char *format = fmt;
    u64 value;
    s32 width;
    s32 precision;
    s32 hexBase;

    ctx.sink.remaining = size;
    ctx.sink.cursor = ctx.start = dst;
    while (*format != 0) {
        if ((u32)(((u8)*format ^ 0x20) - 0xa1) < 0x3c) {
            string_put_char(&ctx.sink, *format++);
            if (*format != 0) {
                string_put_char(&ctx.sink, *format++);
            }
            continue;
        }
        if (*format != '%') {
            string_put_char(&ctx.sink, *format++);
            continue;
        }
        char c;
        flags = 0;
        width = 0;
        spec = format;
        precision = -1;
        radix = 10;
        hexBase = 'a' - 10;
        for (;;) {
            c = *++format;
            switch (c) {
            case '+':
                if (format[-1] != ' ') {
                    break;
                }
                flags |= FLAG_PLUS;
                continue;
            case ' ':
                flags |= FLAG_BLANK;
                continue;
            case '-':
                flags |= FLAG_LEFT;
                continue;
            case '0':
                flags |= FLAG_ZERO;
                continue;
            }
            break;
        }
        if (*format == '*') {
            width = ARG_NEXT(s32);
            format++;
            if (width < 0) {
                width = -width;
                flags |= FLAG_LEFT;
            }
        } else {
            while (*format >= '0' && *format <= '9') {
                width = width * 10 + *format++ - '0';
            }
        }
        if (*format == '.') {
            format++;
            precision = 0;
            if (*format == '*') {
                precision = ARG_NEXT(s32);
                format++;
                if (precision < 0) {
                    precision = -1;
                }
            } else {
                while (*format >= '0' && *format <= '9') {
                    precision = precision * 10 + *format++ - '0';
                }
            }
        }
        switch (*format) {
        case 'h':
            if (*++format != 'h') {
                flags |= FLAG_SHORT;
            } else {
                format++;
                flags |= FLAG_CHAR;
            }
            break;
        case 'l':
            if (*++format != 'l') {
                flags |= FLAG_LONG;
            } else {
                format++;
                flags |= FLAG_LONGLONG;
            }
            break;
        }
        c = *format;
        switch (c) {
        case 'o':
            flags |= FLAG_UNSIGNED;
            radix = 8;
            goto number;
        case 'u':
            flags |= FLAG_UNSIGNED;
            goto number;
        case 'X':
            hexBase = 'A' - 10;
            goto hex;
        case 'p':
            flags |= FLAG_ALT;
            precision = 8;
            goto hex;
        case 'c':
            if (precision >= 0) {
                goto literal;
            }
            {
                s32 ch = ARG_NEXT(s32);
                if (flags & FLAG_LEFT) {
                    string_put_char(&ctx.sink, (char)ch);
                    string_fill_char(&ctx.sink, ' ', width - 1);
                } else {
                    char pad = (char)((flags & FLAG_ZERO) ? '0' : ' ');
                    string_fill_char(&ctx.sink, pad, width - 1);
                    string_put_char(&ctx.sink, (char)ch);
                }
            }
            format++;
            break;
        case 's': {
            const char *str = ARG_NEXT(const char *);
            len = 0;
            if (precision < 0) {
                while (str[len]) {
                    len++;
                }
            } else {
                while (len < precision && str[len]) {
                    len++;
                }
            }
            width -= len;
            if (flags & FLAG_LEFT) {
                string_put_string(&ctx.sink, str, len);
                string_fill_char(&ctx.sink, ' ', width);
            } else {
                char pad;
                pad = (char)((flags & FLAG_ZERO) ? '0' : ' ');
                string_fill_char(&ctx.sink, pad, width);
                string_put_string(&ctx.sink, str, len);
            }
            format++;
            break;
        }
        case '%':
            if (spec + 1 == format) {
                string_put_char(&ctx.sink, *format++);
                continue;
            }
            goto literal;
        default:
        literal:
            string_put_string(&ctx.sink, spec, format - spec);
            continue;
        case 'x':
        hex:
            flags |= FLAG_UNSIGNED;
            radix = 16;
            goto number;
        case 'd':
        case 'i':
        number:
            prefixLength = 0;
            if (flags & FLAG_LEFT) {
                flags &= ~FLAG_ZERO;
            }
            if (precision >= 0) {
                flags &= ~FLAG_ZERO;
            } else {
                precision = 1;
            }
            if (flags & FLAG_UNSIGNED) {
                if (flags & FLAG_CHAR) {
                    value = (u8)ARG_NEXT(u32);
                } else if (flags & FLAG_SHORT) {
                    value = (u16)ARG_NEXT(u32);
                } else if (flags & FLAG_LONGLONG) {
                    value = ARG_NEXT(u64);
                } else {
                    value = ARG_NEXT(u32);
                }
                flags &= ~(FLAG_BLANK | FLAG_PLUS);
                if (flags & FLAG_ALT) {
                    if (radix == 16) {
                        if (value != 0) {
                            prefix[0] = 0x21 + hexBase;
                            prefix[1] = '0';
                            prefixLength = 2;
                        }
                    } else if (radix == 8) {
                        prefix[0] = '0';
                        prefixLength = 1;
                    }
                }
            } else {
                if (flags & FLAG_CHAR) {
                    value = (s8)ARG_NEXT(s32);
                } else if (flags & FLAG_SHORT) {
                    value = (s16)ARG_NEXT(s32);
                } else if (flags & FLAG_LONGLONG) {
                    value = ARG_NEXT(s64);
                } else {
                    value = ARG_NEXT(s32);
                }
                if ((value >> 32) & 0x80000000) {
                    value = ~value + 1;
                    prefix[0] = '-';
                    prefixLength = 1;
                } else if (value == 0 && precision == 0) {
                } else if (flags & FLAG_PLUS) {
                    prefix[0] = '+';
                    prefixLength = 1;
                } else if (flags & FLAG_BLANK) {
                    prefix[0] = ' ';
                    prefixLength = 1;
                }
            }
            digitCount = 0;
            switch (radix) {
            case 8:
                while (value != 0) {
                    s32 digit = value & 7;
                    value >>= 3;
                    digits[digitCount++] = digit + '0';
                }
                break;
            case 10:
                if ((value >> 32) == 0) {
                    u32 small = (u32)value;
                    while (small != 0) {
                        u32 quotient = small / 10;
                        u32 rem = small - quotient * 10;
                        small = quotient;
                        digits[digitCount++] = rem + '0';
                    }
                } else {
                    while (value != 0) {
                        u64 quotient = value / 10;
                        digits[digitCount++] = (u32)(value - quotient * 10) + '0';
                        value = quotient;
                    }
                }
                break;
            case 16:
                while (value != 0) {
                    s32 digit = value & 0xf;
                    value = value >> 4;
                    digits[digitCount++] = digit < 10 ? digit + '0' : digit + hexBase;
                }
                break;
            }
            if (prefixLength > 0 && prefix[0] == '0') {
                digits[digitCount++] = '0';
                prefixLength = 0;
            }
            precision -= digitCount;
            if (flags & FLAG_ZERO) {
                if (precision < (width - digitCount - prefixLength)) {
                    precision = (width - digitCount - prefixLength);
                }
            }
            if (precision > 0) {
                width -= precision;
            }
            width -= prefixLength + digitCount;
            left = flags & FLAG_LEFT;
            if (!left) {
                string_fill_char(&ctx.sink, ' ', width);
            }
            while (prefixLength > 0) {
                string_put_char(&ctx.sink, prefix[--prefixLength]);
            }
            string_fill_char(&ctx.sink, '0', precision);
            while (digitCount > 0) {
                string_put_char(&ctx.sink, digits[--digitCount]);
            }
            if (left) {
                string_fill_char(&ctx.sink, ' ', width);
            }
            format++;
            break;
        }
    }
    if (ctx.sink.remaining != 0) {
        *ctx.sink.cursor = 0;
    } else if (size != 0) {
        ctx.start[size - 1] = 0;
    }
    return ctx.sink.cursor - ctx.start;
}
