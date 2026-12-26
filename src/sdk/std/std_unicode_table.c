#include "global.h"
#include "types.h"
#include "sdk/std/std_unicode.h"

void STDi_GetUnicodeConversionTable(u32 *unicodeToSjis, u32 *sjisToUnicode) {
    if (unicodeToSjis != NULL) {
        *unicodeToSjis = stdUnicodeToSjisTable;
    }
    if (sjisToUnicode != NULL) {
        *sjisToUnicode = stdSjisToUnicodeTable;
    }
}
