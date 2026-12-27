#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#pragma optimization_level 2

// Returns the position of the next '/' or backslash from pos, or of the end of the string.
s32 FSi_IncrementSjisPositionToSlash(const char *path, s32 pos) {
    s8 c;
    while ((c = path[pos]) != 0 && (u8)c != '/' && (u8)c != 0x5c) {
        pos = pos + 1 + ((u32)(((c & 0xff) ^ 0x20) - 0xa1) < 0x3c);
    }
    return pos;
}
