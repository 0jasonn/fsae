#ifndef SDK_OS_OS_WRAP_API_H
#define SDK_OS_OS_WRAP_API_H

// Functions defined in src/engine/os_wrap*.cpp.

#include "engine/entity.h"
#include "sdk/os/os_lock.h"

#ifdef __cplusplus
extern "C" {
#endif
// OSi_DoLockByWord / OSi_DoUnlockByWord with FIQ left enabled (TwlSDK OS_LockByWord, OS_UnlockByWord).
s32 Os_DoLockByWordWrap(u16 lockId, OsLockWord *lock, void (*control)(void));
s32 Os_DoUnlockByWordWrap(u16 lockId, OsLockWord *lock, void (*control)(void));
void OS_Init(void);
void OSi_IrqDma0(void);
#ifdef __cplusplus
}
#endif

#endif
