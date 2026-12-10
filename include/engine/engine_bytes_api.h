#ifndef ENGINE_ENGINE_BYTES_API_H
#define ENGINE_ENGINE_BYTES_API_H

// Functions defined in src/engine/engine_bytes*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u8 *FindByteBackward(const u8 *buf, int value, u32 count);
void CopyBytes(void *dst, const void *src, u32 size); // memcpy (0x02005dc0)
#ifdef __cplusplus
}
#endif

#endif
