#ifndef SDK_STD_STD_UNICODE_H
#define SDK_STD_STD_UNICODE_H

// TwlSDK STD Shift-JIS / UTF-16 conversion (std_unicode.c).
#include "types.h"

// Callback of the converters for a character that has no conversion: (output, output length, input, remaining input).
typedef s32 (*StdConvertCallback)(void *output, s32 *outputLength, const void *input, s32 *remaining);

// Conversion tables the converters read through. The tables themselves are library data and stay in the ROM image.
extern const u8 *stdUnicodeToSjisTable;  // UTF-16 to Shift-JIS, two bytes per character
extern const u16 *stdSjisToUnicodeTable; // Shift-JIS (two byte characters) to UTF-16
extern const u8 stdUnicodeToSjisData[];
extern const u16 stdSjisToUnicodeData[];

#ifdef __cplusplus
extern "C" {
#endif
// Stores the two table addresses above (stdconv_table_wrap calls it).
void STDi_GetUnicodeConversionTable(u32 *table0, u32 *table1);
s32 STD_ConvertStringUnicodeToSjis(char *dst, s32 *dstLength, const u16 *src, s32 *srcLength,
                                   StdConvertCallback callback);
s32 STD_ConvertStringSjisToUnicode(u16 *dst, s32 *dstLength, const char *src, s32 *srcLength,
                                   StdConvertCallback callback);
#ifdef __cplusplus
}
#endif

#endif
