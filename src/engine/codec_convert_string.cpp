#include "engine/codec.h"
#include "engine/str_api.h"
#include "types.h"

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

