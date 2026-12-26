#ifndef SDK_FATFS_ENGINE_WORD_API_H
#define SDK_FATFS_ENGINE_WORD_API_H

// Functions defined in src/engine/engine_word*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 FATFS_IsInitialized(void);
extern u32 fatfsInitialized;
#ifdef __cplusplus
}
#endif

#endif
