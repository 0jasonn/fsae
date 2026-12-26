#pragma opt_strength_reduction off
#include "types.h"
#include "sdk/std/std_unicode.h"

static inline BOOL StdSjisLead(int c) {
    return ((u32)((u8)c ^ 0x20) - 0xa1) < 0x3c;
}

static inline BOOL StdSjisTrail(int c) {
    return c != 0x7f && (u8)(c - 0x40) <= 0xbc;
}

static inline int StdSjisIndex(u32 c, int c1) {
    return (c - (0x81 + (c >= 0xe0 ? 0x40 : 0))) * 0xc0 + c1;
}

static inline BOOL StdSjisPair(const char *p) {
    BOOL valid = FALSE;

    if (StdSjisLead(p[0])) {
        if (StdSjisTrail(p[1])) {
            valid = TRUE;
        }
    }
    return valid;
}

// MI_StoreLE16
static inline void StdStoreLE16(u16 *ptr, u16 value) {
    u8 *p = (u8 *)ptr;
    p[0] = (u8)(value & 0xff);
    p[1] = (u8)(value >> 8);
}

// STD_ConvertStringSjisToUnicode (0x0201e4c4), the twin of std_unicode_to_sjis.c. ASCII and half-width katakana map
// directly, two-byte codes go through the table; codes without a conversion go to the callback.
s32 STD_ConvertStringSjisToUnicode(u16 *dst, s32 *dstLength, const char *src, s32 *srcLength,
                                   StdConvertCallback callback) {
    s32 result = 0;
    int srcPos;
    s32 dstPos;
    s32 srcMax;
    s32 dstMax;

    if (src == NULL) {
        return 2;
    }
    srcPos = 0;
    dstPos = 0;
    srcMax = (srcLength != NULL && *srcLength >= 0) ? *srcLength : 0x7fffffff;
    dstMax = (dst != NULL && dstLength != NULL && *dstLength >= 0) ? *dstLength : 0x7fffffff;
    while (dstPos < dstMax && srcPos < srcMax) {
        u16 out[4];
        s32 outCount = 0;
        s32 srcUsed;
        u32 ch = (u8)src[srcPos];

        if (ch == 0) {
            break;
        }
        if (ch <= 0x7e) {
            out[0] = ch;
            srcUsed = 1;
            outCount = 1;
        } else if (ch >= 0xa1 && ch <= 0xdf) {
            out[0] = ch + 0xff61 - 0xa1;
            srcUsed = 1;
            outCount = 1;
        } else if (StdSjisPair(src + srcPos)) {
            srcUsed = 2;
            if (srcPos + 2 <= srcMax) {
                int index = StdSjisIndex(ch, (u8)src[srcPos + 1]);

                out[0] = ((const u16 *)stdSjisToUnicodeTable)[index - 0x40];
                outCount = (out[0] != 0) ? 1 : 0;
            }
        }
        if (outCount == 0) {
            if (callback == NULL) {
                result = 3;
            } else {
                srcUsed = srcMax - srcPos;
                outCount = 4;
                result = callback(out, &outCount, src + srcPos, &srcUsed);
            }
            if (result != 0) {
                break;
            }
        }
        if (srcPos + srcUsed > srcMax || dstPos + outCount > dstMax) {
            break;
        }
        if (dst != NULL) {
            int i;

            for (i = 0; i < outCount; i++) {
                StdStoreLE16(&dst[dstPos + i], out[i]);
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
    return result;
}
#pragma opt_strength_reduction reset
