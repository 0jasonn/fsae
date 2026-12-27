#ifndef ENGINE_ENGINE_BYTES_API_H
#define ENGINE_ENGINE_BYTES_API_H

// Memory functions of the C library (src/engine/mem.cpp).

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u8 *FindByteBackward(const u8 *buf, int value, u32 count);
void *CopyBytes(void *dst, const void *src, u32 count); // memcpy (0x02005dc0), returns dst
void *Mem_Set(void *dst, s32 value, u32 size); // memset (0x02005de0), returns dst
#ifdef __cplusplus
}
#endif

#endif
