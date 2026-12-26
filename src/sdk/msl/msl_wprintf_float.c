#include "engine/codec.h"
#include "engine/decnum.h"
#include "engine/str_api.h"
#include "engine/string16_copy.h"
#include "sdk/msl/msl_printf.h"

// Floating point conversion (%e %E %f %F %g %G) of a double: writes backwards from end and returns the start of the
// string, or 0 when it would exceed 509 characters. The digits are built as bytes in a local buffer; p also serves as
// the pointer for the special-value texts (the ROM gives both the same register roles) and the result is widened at the end.
u16 *wfloat2str(f64 num, u16 *end, WPrintFormat format) {
    u8 *p;
    u16 *out;
    u8 buffer[0x200];
    s32 i;
    s32 intDigits;
    MslDecimal dec;
    s32 exponent;
    u8 expSign;
    u8 *q;
    s32 count;
    MslDecForm form;
    s32 fraction;

    if (format.precision > 509) {
        return 0;
    }
    form.style = 0;
    form.digits = 32;
    DecNum_Format((DecNumFormat *)&form, num, (DecNum *)&dec);
    q = dec.text + dec.length;
    while (dec.length > 1 && *--q == '0') {
        dec.length--;
        dec.exp++;
    }
    switch (dec.text[0]) {
    case '0':
        dec.exp = 0;
        break;
    case 'I':
        if (num < 0.0) {
            p = (u8 *)(end - 5);
            if (MSL_ISWUPPER(format.conversionChar)) {
                Str_CopyWide((u16 *)p, mslWideTextNegInfUpper);
            } else {
                Str_CopyWide((u16 *)p, mslWideTextNegInfLower);
            }
        } else {
            p = (u8 *)(end - 4);
            if (MSL_ISWUPPER(format.conversionChar)) {
                Str_CopyWide((u16 *)p, mslWideTextInfUpper);
            } else {
                Str_CopyWide((u16 *)p, mslWideTextInfLower);
            }
        }
        return (u16 *)p;
    case 'N':
        if (dec.sign) {
            p = (u8 *)(end - 5);
            if (MSL_ISWUPPER(format.conversionChar)) {
                Str_CopyWide((u16 *)p, mslWideTextNegNanUpper);
            } else {
                Str_CopyWide((u16 *)p, mslWideTextNegNanLower);
            }
        } else {
            p = (u8 *)(end - 4);
            if (MSL_ISWUPPER(format.conversionChar)) {
                Str_CopyWide((u16 *)p, mslWideTextNanUpper);
            } else {
                Str_CopyWide((u16 *)p, mslWideTextNanLower);
            }
        }
        return (u16 *)p;
    }
    dec.exp += dec.length - 1;
    p = buffer + 0x200;
    p--;
    *p = 0;
    switch (format.conversionChar) {
    case 'g':
    case 'G':
        if (dec.length > format.precision) {
            DecNum_RoundDigits2((DecNum *)&dec, format.precision);
        }
        if (dec.exp < -4 || dec.exp >= format.precision) {
            if (format.alternateForm) {
                format.precision--;
            } else {
                format.precision = dec.length - 1;
            }
            if (format.conversionChar == 'g') {
                format.conversionChar = 'e';
            } else {
                format.conversionChar = 'E';
            }
            goto exponentForm;
        }
        if (format.alternateForm) {
            format.precision -= dec.exp + 1;
        } else {
            format.precision = dec.length - (dec.exp + 1);
            if (format.precision < 0) {
                format.precision = 0;
            }
        }
        goto fixedForm;
    case 'e':
    case 'E':
    exponentForm:
        if (dec.length > format.precision + 1) {
            DecNum_RoundDigits2((DecNum *)&dec, format.precision + 1);
        }
        exponent = dec.exp;
        expSign = '+';
        count = 0;
        if (exponent < 0) {
            exponent = -exponent;
            expSign = '-';
        }
        while (exponent != 0 || count < 2) {
            p--;
            *p = exponent % 10 + '0';
            exponent /= 10;
            count++;
        }
        p--;
        *p = expSign;
        p--;
        *p = format.conversionChar;
        if (buffer - p + format.precision > 509) {
            return 0;
        }
        if (dec.length < format.precision + 1) {
            i = format.precision + 2 - dec.length;
            while (--i != 0) {
                p--;
                *p = '0';
            }
        }
        q = dec.text + dec.length;
        for (i = dec.length - 1; i != 0; i--) {
            q--;
            p--;
            *p = *q;
        }
        if (format.precision != 0 || format.alternateForm) {
            p--;
            *p = '.';
        }
        p--;
        *p = dec.text[0];
        if (dec.sign) {
            p--;
            *p = '-';
        } else if (format.signOptions == MSL_SIGN_ALWAYS) {
            p--;
            *p = '+';
        } else if (format.signOptions == MSL_SIGN_SPACE) {
            p--;
            *p = ' ';
        }
        break;
    case 'f':
    case 'F':
    fixedForm:
        fraction = dec.length - dec.exp - 1;
        if (fraction < 0) {
            fraction = 0;
        }
        if (fraction > format.precision) {
            DecNum_RoundDigits2((DecNum *)&dec, dec.length - (fraction - format.precision));
            fraction = dec.length - dec.exp - 1;
            if (fraction < 0) {
                fraction = 0;
            }
        }
        intDigits = dec.exp + 1;
        if (intDigits < 0) {
            intDigits = 0;
        }
        if (intDigits + fraction > 509) {
            return 0;
        }
        q = dec.text + dec.length;
        for (i = 0; i < format.precision - fraction; i++) {
            p--;
            *p = '0';
        }
        for (i = 0; i < fraction && i < dec.length; i++) {
            q--;
            p--;
            *p = *q;
        }
        for (; i < fraction; i++) {
            p--;
            *p = '0';
        }
        if (format.precision != 0 || format.alternateForm) {
            p--;
            *p = '.';
        }
        if (intDigits != 0) {
            for (i = 0; i < intDigits - dec.length; i++) {
                p--;
                *p = '0';
            }
            for (; i < intDigits; i++) {
                q--;
                p--;
                *p = *q;
            }
        } else {
            p--;
            *p = '0';
        }
        if (dec.sign) {
            p--;
            *p = '-';
        } else if (format.signOptions == MSL_SIGN_ALWAYS) {
            p--;
            *p = '+';
        } else if (format.signOptions == MSL_SIGN_SPACE) {
            p--;
            *p = ' ';
        }
        break;
    }
    out = end - Str_Length(p) - 1;
    Codec_BytesToWide(out, p, Str_Length(p));
    return out;
}
