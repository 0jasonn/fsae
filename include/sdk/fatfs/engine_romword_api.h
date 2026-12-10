#ifndef SDK_FATFS_ENGINE_ROMWORD_API_H
#define SDK_FATFS_ENGINE_ROMWORD_API_H

// Functions defined in src/engine/engine_romword*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 Engine_ReadRomWord(void);
extern u32 data_020dfb40;
#ifdef __cplusplus
}
#endif

#endif
