#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
#include "global.h"
#include "types.h"
#include "sdk/std/std_unicode.h"

typedef struct StdRange {
    u32 start;
    s32 count;
} StdRange;

// The ranges of UTF-16 codes that the table covers: start and count
static const u32 sUnicodeRanges[] = {
    0x0000, 0x0480,
    0x2000, 0x0680,
    0x3000, 0x0400,
    0x4e00, 0x51a8,
    0xf928, 0x06be,
};

// MI_LoadLE16
static inline u16 LoadLE16(const void *p) { return (u16)(((const u8 *)p)[0] | (((const u8 *)p)[1] << 8)); }

// STD_ConvertStringUnicodeToSjis (0x0201e6f8). Private use codes map to the user area (lead bytes 0xf0 up), the rest
// through the five ranges into the table; codes without a conversion go to the callback.
s32 STD_ConvertStringUnicodeToSjis(char *dst, s32 *dstLength, const u16 *src, s32 *srcLength,
                                   StdConvertCallback callback) {
    s32 result = 0;

    if (src == NULL) {
        result = 2;
    } else {
        s32 srcPos = 0;
        s32 dstPos = 0;
        s32 srcMax = ((srcLength != NULL) && (*srcLength >= 0)) ? *srcLength : 0x7fffffff;
        s32 dstMax = ((dst != NULL) && (dstLength != NULL) && (*dstLength >= 0)) ? *dstLength : 0x7fffffff;

        while ((dstPos < dstMax) && (srcPos < srcMax)) {
            char out[4];
            s32 outCount;
            s32 srcUsed;
            u32 ch;

            outCount = 0;
            srcUsed = 1;
            ch = LoadLE16(&src[srcPos]);

            if (ch == 0) {
                break;
            }
            if ((ch >= 0xe000) && (ch < 0xf8ff)) {
                u32 offset = ch - 0xe000;
                u32 lead = offset / 0xbc;
                offset -= lead * 0xbc;
                out[0] = (char)(lead + 0xf0);
                out[1] = (char)(offset + (offset < 0x3f ? 0x40 : 0x41));
                outCount = 2;
            } else {
                s32 i;
                s32 index = 0;
                for (i = 0; i < 5; i++) {
                    s32 diff = ch - ((const StdRange *)sUnicodeRanges)[i].start;
                    if (diff < 0) {
                        break;
                    }
                    if (diff < ((const StdRange *)sUnicodeRanges)[i].count) {
                        s32 n = index + diff;
                        const u8 *p = stdUnicodeToSjisTable + n * 2;
                        out[0] = stdUnicodeToSjisTable[n * 2];
                        if (out[0]) {
                            out[1] = p[1];
                            outCount = out[1] ? 2 : 1;
                        }
                        break;
                    }
                    index += ((const StdRange *)sUnicodeRanges)[i].count;
                }
            }
            if (outCount == 0) {
                if (callback == NULL) {
                    result = 3;
                } else {
                    srcUsed = srcMax - srcPos;
                    outCount = 4;
                    result = callback(out, &outCount, &src[srcPos], &srcUsed);
                }
                if (result != 0) {
                    break;
                }
            }
            if ((srcPos + srcUsed > srcMax) || (dstPos + outCount > dstMax)) {
                break;
            }
            if (dst != NULL) {
                s32 i;
                for (i = 0; i < outCount; i++) {
                    s32 j = dstPos + i;
                    dst[j] = out[i];
                }
            }
            dstPos += outCount;
            srcPos += srcUsed;
        }
        if (srcLength != NULL) {
            *srcLength = srcPos;
        }
        if (dstLength != NULL) {
            *dstLength = dstPos;
        }
    }
    return result;
}
#pragma opt_loop_invariants reset
#pragma opt_strength_reduction reset
