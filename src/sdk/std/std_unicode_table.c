#include "global.h"
#include "types.h"
#include "sdk/std/std_unicode.h"

// Stores the addresses of the Unicode/Shift-JIS conversion tables into the pointers that are not NULL.
void STDi_GetUnicodeConversionTable(u32 *unicodeToSjis, u32 *sjisToUnicode) {
    if (unicodeToSjis != NULL) {
        *unicodeToSjis = (u32)stdUnicodeToSjisTable;
    }
    if (sjisToUnicode != NULL) {
        *sjisToUnicode = (u32)stdSjisToUnicodeTable;
    }
}
