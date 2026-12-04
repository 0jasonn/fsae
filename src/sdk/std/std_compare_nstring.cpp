#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "sdk/std/std_string.h"

// STD_CompareNString(a, b, count) (0x0201daa8): strncmp, with the same word-at-a-time fast path as STD_CompareString.
s32 STD_CompareNString(const char *a, const char *b, s32 count) {
    u32 offsetB;
    s32 limit;
    u32 offsetA;
    s32 i;
    u32 wordA;
    u32 charA;
    u32 wordB;
    u32 charB;

    if (count != 0) {
        offsetA = (u32)a & 3;
        offsetB = (u32)b & 3;
        i = 0;
        if (!(offsetA ^ offsetB)) {
            if (offsetA != 0) {
                while (i + offsetA < 4 && i < count) {
                    charA = (u8)a[i];
                    charB = (u8)b[i];
                    if (charA != charB || charA == 0) {
                        return charA - charB;
                    }
                    i++;
                }
            }
            limit = count - 4;
            while (i <= limit) {
                wordA = *(const u32 *)(a + i);
                wordB = *(const u32 *)(b + i);
                if (wordA != wordB) {
                    break;
                }
                if (~(((wordA & 0x7f7f7f7f) + 0x7f7f7f7f) | wordA | 0x7f7f7f7f)) {
                    break;
                }
                i += 4;
            }
        }
        while (i < count) {
            charA = (u8)a[i];
            charB = (u8)b[i];
            if (charA != charB || charA == 0) {
                return charA - charB;
            }
            i++;
        }
    }
    return 0;
}
