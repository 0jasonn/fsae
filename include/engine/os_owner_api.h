#ifndef ENGINE_OS_OWNER_API_H
#define ENGINE_OS_OWNER_API_H

// Functions defined in src/engine/os_owner*.cpp.

#include "engine/entity.h"

s32 GetOwnerLanguageCode(void);

extern "C" {
u8 OS_getOwnerFlag(void);
}

#endif
