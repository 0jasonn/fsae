#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/mem_api.h"
#include "engine/engine_bytes_api.h"

// Memory functions of the C library: byte copy, fill, search and compare.

// Byte copy helper used by the engine (no original name; was CopyBytes). Copies count bytes front to back and
// returns dst.
void *CopyBytes(void *dst, const void *src, u32 count) {
    u8 *out;
    const u8 *in;
    u8 byte;

    out = (u8 *)dst;
    in = (const u8 *)src;
    if (count == 0) {
        return dst;
    }
    do {
        byte = *in++;
        count--;
        *out++ = byte;
    } while (count != 0);
    return dst;
}

// Fills size bytes at dst with value and returns dst.
void *Mem_Set(void *dst, s32 value, u32 size) {
    Mem_SetCore(dst, value, size);
    return dst;
}

// Byte search helpers used by the engine (no original names; were FindByteForward and FindByteBackward). Both return the
// address of the first (forward) or last (backward) byte equal to value within count bytes, or NULL.

extern "C" u8 *FindByteForward(const u8 *buf, int value, u32 count);

u8 *FindByteForward(const u8 *buf, int value, u32 count) {
    u8 wanted;
    u8 byte;

    wanted = (u8)value;
    if (count != 0) {
        do {
            byte = *buf++;
            if (byte == wanted) {
                return (u8 *)(buf - 1);
            }
            count--;
        } while (count != 0);
    }
    return NULL;
}

u8 *FindByteBackward(const u8 *buf, int value, u32 count) {
    u8 wanted;
    u8 byte;

    wanted = (u8)value;
    buf += count;
    if (count != 0) {
        do {
            byte = *--buf;
            if (byte == wanted) {
                return (u8 *)buf;
            }
            count--;
        } while (count != 0);
    }
    return NULL;
}

extern "C" s32 Mem_Compare(const u8 *left, const u8 *right, u32 count);

// Compares count bytes: 0 when equal, -1 when the first differing byte of left is lower, 1 otherwise.
s32 Mem_Compare(const u8 *left, const u8 *right, u32 count) {
    while (count != 0) {
        if (*left++ != *right++) {
            return left[-1] < right[-1] ? -1 : 1;
        }
        count--;
    }
    return 0;
}

// Fills size bytes at dst with value. Short fills go byte by byte; longer ones align dst to 4, write 32-byte
// blocks of the repeated word, then the remaining whole words, then the tail bytes.
void Mem_SetCore(void *dst, s32 value, u32 size) {
    u8 *bytes;
    u32 fill;

    u32 blocks;
    u32 words;
    u32 *wordPtr;

    bytes = (u8 *)dst;
    fill = (u8)value;
    if (size >= 0x20) {
        u32 misalign;
        misalign = (-(u32)bytes) & 3;
        if (misalign != 0) {
            size -= misalign;
            do {
                *bytes++ = fill;
            } while (--misalign != 0);
        }
        if (fill != 0) { fill |= (fill << 24) | (fill << 16) | (fill << 8); }
        wordPtr = (u32 *)bytes;
        for (blocks = size >> 5; blocks != 0; blocks--) {
            wordPtr[0] = fill;
            wordPtr[1] = fill;
            wordPtr[2] = fill;
            wordPtr[3] = fill;
            wordPtr[4] = fill;
            wordPtr[5] = fill;
            wordPtr[6] = fill;
            wordPtr[7] = fill;
            wordPtr += 8;
        }
        for (words = (size & 0x1f) >> 2; words != 0; words--) {
            *wordPtr++ = fill;
        }
        bytes = (u8 *)wordPtr;
        size &= 3;
    }
    while (size != 0) {
        *bytes++ = fill;
        size--;
    }
}
