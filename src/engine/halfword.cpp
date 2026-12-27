#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/halfword_api.h"

extern "C" void *memcpy(void *dst, const void *src, u32 count);
extern "C" void *wmemcpy(void *dst, const void *src, u32 count);

// Copies count halfwords (count * 2 bytes) through memcpy.
void *wmemcpy(void *dst, const void *src, u32 count) {
    return memcpy(dst, src, count * 2);
}

// Returns the first halfword in buf equal to value within count halfwords, or NULL.
u16 *wmemchr(const u16 *buf, s32 value, u32 count) {
    while (count != 0) {
        if (*buf == value) {
            return (u16 *)buf;
        }
        buf++;
        count--;
    }
    return NULL;
}
