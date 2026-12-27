#ifndef ENGINE_ENGINE_BYTES_API_H
#define ENGINE_ENGINE_BYTES_API_H

// Memory functions of the C library (src/engine/mem.cpp).

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u8 *__memrchr(const u8 *buf, int value, u32 count);
void *memcpy(void *dst, const void *src, u32 count); // returns dst
void *memset(void *dst, s32 value, u32 size); // returns dst
#ifdef __cplusplus
}
#endif

#endif
