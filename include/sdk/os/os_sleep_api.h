#ifndef SDK_OS_OS_SLEEP_API_H
#define SDK_OS_OS_SLEEP_API_H

// Functions defined in src/engine/os_sleep*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void OS_Sleep(u32 count);
#ifdef __cplusplus
}
#endif

#endif
