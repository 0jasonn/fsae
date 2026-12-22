#include "engine/functions.h"

// Copies a NUL-terminated string (MSL strcpy), a word at a time once both pointers have the same alignment.
u8 *Str_Copy(u8 *dst, const u8 *src) {
    u8 *out;
    const u8 *in;
    u32 align;
    u32 word;
    u32 tmp;
    u32 lowMagic = 0xfefefeff;
    u32 highMagic = 0x80808080;

    in = src;
    out = dst;
    align = (u32)in & 3;
    if (((u32)out & 3) != align) {
        goto bytes;
    }
    if (align != 0) {
        if ((*out = *in) == 0) {
            return dst;
        }
        for (align = 3 - align; align != 0; align--) {
            if ((*++out = *++in) == 0) {
                return dst;
            }
        }
        out++;
        in++;
    }
    word = *(u32 *)in;
    tmp = word + lowMagic;
    tmp &= ~word;
    if ((tmp & highMagic) != 0) {
        goto bytes;
    }
    out -= 4;
    do {
        out += 4;
        *(u32 *)out = word;
        in += 4;
        word = *(u32 *)in;
        tmp = word + lowMagic;
        tmp &= ~word;
    } while ((tmp & highMagic) == 0);
    out += 4;
bytes:
    if ((*out = *in) == 0) {
        return dst;
    }
    do {
        if ((*++out = *++in) == 0) {
            return dst;
        }
    } while (1);
}

// Copy at most count bytes, pad after a NUL, and return the original destination.
u8 *Str_CopyN(u8 *dst, const u8 *src, u32 count) {
    u8 *out;
    u8 *current;

    out = dst;
    if (count == 0) {
        return dst;
    }
    do {
        current = out;
        *out++ = *src++;
        if (*current == 0) {
            count--;
            while (count != 0) {
                *out++ = 0;
                count--;
            }
            return dst;
        }
        count--;
    } while (count != 0);
    return dst;
}
