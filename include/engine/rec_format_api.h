#ifndef ENGINE_REC_FORMAT_API_H
#define ENGINE_REC_FORMAT_API_H

// Functions defined in src/engine/rec_format*.cpp.

#include "engine/entity.h"

extern "C" {
s32 ResourcePath_find(void *dst, s32 size, const u8 *rootDir, u32 type, s32 name);
s32 ResourcePath_findVariant(void *dst, s32 size, const u8 *rootDir, u32 type, u16 variant, s32 name);
BOOL ArcResourceAccessor_exists(void *self, u32 value, u16 half, s32 arg);
s32 ArcResourceAccessor_find(void *self, u32 value, s32 arg);
s32 ArcResourceAccessor_findCommon(void *self, u32 value, s32 arg);
}

#endif
