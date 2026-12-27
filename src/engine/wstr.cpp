#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/string16_copy.h"
#include "knife/message/wstr_api.h"

// Wide (16-bit) string helpers (0x0200a3ac to 0x0200a41c): length, copy and character search.

// Length of a NUL-terminated halfword string (not counting the terminator).
extern "C" u32 Wstr_Length(const u16 *str);

u32 Wstr_Length(const u16 *str) {
    u32 length;

    length = -1;
    do {
        length++;
    } while (*str++ != 0);
    return length;
}

// Copies the NUL-terminated wide string src to dst and returns dst.
u16 *Str_CopyWide(u16 *dst, const u16 *src) {
    u16 *cursor = dst;
    while ((*cursor++ = *src++) != 0) {
    }
    return dst;
}

// Finds the first halfword equal to value in a NUL-terminated string; a zero value finds the terminator. NULL when
// absent.
u16 *Wstr_FindChar(const u16 *str, s32 value) {
    s32 wanted;
    u16 unit;

    wanted = value;
    unit = *str++;
    if (unit != 0) {
        do {
            if (unit == wanted) {
                return (u16 *)(str - 1);
            }
            unit = *str++;
        } while (unit != 0);
    }
    return (wanted != 0) ? NULL : (u16 *)(str - 1);
}
