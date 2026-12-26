#ifndef SDK_OS_DEVICE_FLAGS_API_H
#define SDK_OS_DEVICE_FLAGS_API_H

// TwlSDK console type: OS_GetConsoleType (src/sdk/os/device_flags.c) caches it, OSi_DetectDeviceType and
// OS_IsRunOnEmulator follow it in the ROM.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 OS_GetConsoleType(void);
u32 OSi_DetectDeviceType(void);
BOOL OS_IsRunOnEmulator(void);
#ifdef __cplusplus
}
#endif

#endif
