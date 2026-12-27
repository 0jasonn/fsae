#include "engine/record_cursor.h"
#include "engine/functions.h"

// The first three low bits select a one-, two-, three-, or four-byte value.
// This form sign-extends the head before appending the remaining bytes.
extern "C" const u8 *ReadPackedS32(const u8 *src, u32 *out) {
    s32 head = (s8)src[0];
    if (!(head & 1)) {
        *out = head >> 1;
        return src + 1;
    }
    u32 a = src[1];
    if (!(head & 2)) {
        *out = (u32)(head >> 2) << 8 | a;
        return src + 2;
    }
    u32 b = src[2];
    if (!(head & 4)) {
        *out = (u32)(head >> 3) << 16 | a << 8 | b;
        return src + 3;
    }
    u32 c = src[3];
    *out = (u32)(head >> 3) << 24 | a << 16 | b << 8 | c;
    return src + 4;
}
// Reads an unsigned number packed in 1 to 4 bytes (low bits of the first byte give the length) into *out and returns
// the next byte.
extern "C" const u8 *ReadPackedU32(const u8 *src, u32 *out) {
    u32 head = src[0];
    if (!(head & 1)) {
        *out = head >> 1;
        return src + 1;
    }
    u32 a = src[1];
    if (!(head & 2)) {
        *out = (u32)(head >> 2) << 8 | a;
        return src + 2;
    }
    u32 b = src[2];
    if (!(head & 4)) {
        *out = (u32)(head >> 3) << 16 | a << 8 | b;
        return src + 3;
    }
    u32 c = src[3];
    *out = (u32)(head >> 3) << 24 | a << 16 | b << 8 | c;
    return src + 4;
}

