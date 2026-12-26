#ifndef SDK_MSL_MSL_PRINTF_H
#define SDK_MSL_MSL_PRINTF_H

// Metrowerks Standard Library printf support: the conversion specification and the integer/float to string helpers.
#include "types.h"

// Justification options.
enum { MSL_LEFT_JUSTIFY = 0, MSL_RIGHT_JUSTIFY = 1, MSL_ZERO_FILL = 2 };
// Sign options.
enum { MSL_SIGN_ONLY_MINUS = 0, MSL_SIGN_ALWAYS = 1, MSL_SIGN_SPACE = 2 };

// Parsed conversion specification of the narrow-character printf, passed by value to the number conversion helpers.
typedef struct PrintFormat {
    u8 justification;      // 0x00
    u8 signOptions;        // 0x01
    u8 precisionSpecified; // 0x02
    u8 alternateForm;      // 0x03
    u8 argumentOptions;    // 0x04
    u8 conversionChar;     // 0x05
    u8 unk_06[2];          // 0x06
    s32 fieldWidth;        // 0x08
    s32 precision;         // 0x0c
} PrintFormat;

// The same for the wide-character printf: the conversion character is 16 bits wide.
typedef struct WPrintFormat {
    u8 justification;      // 0x00
    u8 signOptions;        // 0x01
    u8 precisionSpecified; // 0x02
    u8 alternateForm;      // 0x03
    u8 argumentOptions;    // 0x04
    u8 unk_05;             // 0x05
    u16 conversionChar;    // 0x06
    s32 fieldWidth;        // 0x08
    s32 precision;         // 0x0c
} WPrintFormat;

// Argument size modifiers (PrintFormat.argumentOptions).
enum {
    MSL_ARG_NORMAL = 0,
    MSL_ARG_CHAR = 1,
    MSL_ARG_SHORT = 2,
    MSL_ARG_LONG = 3,
    MSL_ARG_LONG_LONG = 4,
    MSL_ARG_WIDE_CHAR = 5,
    MSL_ARG_INTMAX = 6,
    MSL_ARG_SIZE_T = 7,
    MSL_ARG_PTRDIFF = 8,
    MSL_ARG_LONG_DOUBLE = 9
};

// Character class table of the MSL ctype (16-bit entries for the 128 ASCII characters, bit 3 = digit). The symbol
// table labels this area as part of the thumb function func_020c8d20; it is data.
extern const u16 __ctype_mapC[];
// The wide-character class table (same layout).
extern const u16 __wctype_mapC[];
#define MSL_ISUPPER(c) ((c) < 0x80 ? (__ctype_mapC[c] & 0x200) : 0)
#define MSL_ISWUPPER(c) ((c) >= 0x80 ? 0 : (__wctype_mapC[c] & 0x200))
#define MSL_ISDIGIT(c) ((u32)(c) < 0x80 ? (__ctype_mapC[c] & 8) : 0)

// Decimal record filled in by the double to decimal conversion (DecNum_Format): sign, exponent and a digit string whose
// first character is '0' (zero), 'I' (infinity), 'N' (not a number) or the first digit.
typedef struct MslDecimal {
    u8 sign;       // 0x00
    u8 unused;     // 0x01
    s16 exp;       // 0x02
    u8 length;     // 0x04
    u8 text[32];   // 0x05
    u8 unused2;    // 0x25
} MslDecimal;

typedef struct MslDecForm {
    u8 style;      // 0x00
    u8 unused;     // 0x01
    s16 digits;    // 0x02
} MslDecForm;

// Text of the special values, copied with their terminator (data in the ROM, one per spelling). Not const: the inline
// copies in float2str only match for a source the compiler cannot prove read-only.
typedef struct MslText4 {
    char c[4];
} MslText4;
typedef struct MslText5 {
    char c[5];
} MslText5;
extern MslText5 mslTextNegInfUpper; // "-INF"
extern MslText5 mslTextNegInfLower; // "-inf"
extern MslText4 mslTextInfUpper; // "INF"
extern MslText4 mslTextInfLower; // "inf"
extern MslText5 mslTextNegNanUpper; // "-NAN"
extern MslText5 mslTextNegNanLower; // "-nan"
extern MslText4 mslTextNanUpper; // "NAN"
extern MslText4 mslTextNanLower; // "nan"

// Wide-character texts of the special values (UTF-16, terminated): zero, infinity and not a number, each as
// negative upper case, negative lower case, upper case, lower case.
extern const u16 mslWideTextNegHexUpper[]; // L"-0X0"
extern const u16 mslWideTextNegHexLower[]; // L"-0x0"
extern const u16 mslWideTextHexUpper[]; // L"0X0"
extern const u16 mslWideTextHexLower[]; // L"0x0"
extern const u16 mslWideTextNegInfUpper[]; // L"-INF"
extern const u16 mslWideTextNegInfLower[]; // L"-inf"
extern const u16 mslWideTextInfUpper[]; // L"INF"
extern const u16 mslWideTextInfLower[]; // L"inf"
extern const u16 mslWideTextNegNanUpper[]; // L"-NAN"
extern const u16 mslWideTextNegNanLower[]; // L"-nan"
extern const u16 mslWideTextNanUpper[]; // L"NAN"
extern const u16 mslWideTextNanLower[]; // L"nan"

#ifdef __cplusplus
extern "C" {
#endif
// Parses the conversion specification that starts at the '%' at fmt (flags, width, precision, length modifier,
// conversion character), taking '*' arguments from *arg, stores the result in *format (conversionChar 0xff when
// invalid) and returns the pointer after the specification.
const u8 *parse_format(const u8 *fmt, u8 **arg, PrintFormat *format);
// Wide-character parse_format (conversionChar 0xffff when invalid).
const u16 *wparse_format(const u16 *fmt, u8 **arg, WPrintFormat *format);
// Wide-character long2str: writes the digits of num backwards, ending just below end (end[-1] is the terminator),
// and returns the start of the string, or 0 when it would not fit.
u16 *wlong2str(s32 num, u16 *end, WPrintFormat format);
// Narrow-character long2str: same as wlong2str with 8-bit characters; returns the start of the string or 0.
u8 *long2str(s32 num, u8 *end, PrintFormat format);
// 64-bit variant (ll length modifier): same layout, 64-bit division through _ll_udiv.
u8 *longlong2str(s64 num, u8 *end, PrintFormat format);
// Hexadecimal floating point conversion (%a / %A) of a double: writes backwards from end, returns the start of the
// string or 0 when the precision is too large.
u8 *double2hex(f64 num, u8 *end, PrintFormat format);
// Floating point conversion (%e %E %f %F %g %G) of a double: writes backwards from end, returns the start of the
// string or 0 when the result would exceed 509 characters.
u8 *float2str(f64 num, u8 *end, PrintFormat format);
// Wide-character variant of float2str.
u16 *wfloat2str(f64 num, u16 *end, WPrintFormat format);
// Wide-character variant of double2hex.
u16 *wdouble2hex(f64 num, u16 *end, WPrintFormat format);
// Wide-character variant of longlong2str.
u16 *wlonglong2str(s64 num, u16 *end, WPrintFormat format);
#ifdef __cplusplus
}
#endif

#endif
