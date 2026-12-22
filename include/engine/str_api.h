#ifndef ENGINE_STR_API_H
#define ENGINE_STR_API_H

// Functions defined in src/engine/str*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 Str_Length(const u8 *str);
#ifdef __cplusplus
}
#endif

#endif
