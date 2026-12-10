#ifndef SDK_SND_MUTEX_WRAP_API_H
#define SDK_SND_MUTEX_WRAP_API_H

// Functions defined in src/engine/mutex_wrap*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void Mutex_LockGlobal(void);
void Mutex_UnlockGlobal(void);
#ifdef __cplusplus
}
#endif

#endif
