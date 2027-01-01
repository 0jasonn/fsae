#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/codec.h"
#include "engine/str_api.h"

// Conversion between byte and wide characters and strings through the codec record (currentLocale.ctype).

// Dispatches one character conversion through the codec record (currentLocale.ctype).
s32 Codec_ConvertChar(u16 *wide, const u8 *src, u32 count) {
    return currentLocale.ctype->convert(wide, src, count);
}

// Single-byte codec: NULL source returns 0, zero count returns -1, otherwise the byte is widened into *wide
// (when wide is set) and the result is 1 for a non-zero byte.
s32 Codec_ByteToWide(u16 *wide, const u8 *src, u32 count) {
    if (src == NULL) {
        return 0;
    }
    if (count == 0) {
        return -1;
    }
    if (wide != NULL) {
        *wide = *src;
    }
    if (*src == 0) {
        return 0;
    }
    return 1;
}

// Stores value through target and returns 1; returns 0 for NULL.
s32 Codec_StoreByte(u8 *target, s32 value) {
    if (target == NULL) {
        return 0;
    }
    *target = value;
    return 1;
}

// Dispatches one byte store through the codec record (currentLocale.ctype).
s32 Codec_StoreChar(u8 *target, s32 value) {
    return currentLocale.ctype->store(target, value);
}

// Converts the NUL-terminated string input to at most max wide characters in output and returns the count, -1 on a bad
// character (0 for a NULL output).
extern "C" s32 Codec_BytesToWide(void *output, const void *input, u32 max) {
    u16 *dst = (u16 *)output;
    const u8 *src = (const u8 *)input;
    u32 count;
    u32 len;
    len = Str_Length(src);
    count = 0;
    if (dst != NULL) {
        while (count < max) {
            if (*src != 0) {
                s32 n = Codec_ConvertChar(dst++, src, len);
                if (n > 0) {
                    src += n;
                    len -= n;
                } else {
                    return -1;
                }
            } else {
                *dst = 0;
                break;
            }
            count++;
        }
    }
    return count;
}

// Encodes the NUL-terminated wide string src into dst, at most max bytes. Each character is encoded through the
// codec into a small temporary and copied out. The terminator is written when the source ends. Returns the number
// of bytes written.
u32 Codec_WideToBytes(u8 *dst, const u16 *src, u32 max) {
    u8 temp[4];
    u32 count;
    s32 written;
    u32 wide;

    count = 0;
    if (dst == NULL || src == NULL) {
        return 0;
    }
    for (;;) {
        wide = *src;
        if (wide == 0) {
            dst[count] = 0;
            break;
        }
        src++;
        written = Codec_StoreChar(temp, wide);
        if (count + written > max) {
            break;
        }
        Str_CopyN(dst + count, temp, written);
        count += written;
        if (count > max) {
            break;
        }
    }
    return count;
}
