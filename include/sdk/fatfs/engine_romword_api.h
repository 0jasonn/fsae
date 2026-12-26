#ifndef SDK_FATFS_ENGINE_ROMWORD_API_H
#define SDK_FATFS_ENGINE_ROMWORD_API_H

// Functions defined in src/engine/engine_romword*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 FATFS_GetArcnameList(void);
extern u32 fatfsArcnameListPtr;
#ifdef __cplusplus
}
#endif

#endif
