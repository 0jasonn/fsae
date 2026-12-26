#ifndef SDK_OS_OS_BOOT_H
#define SDK_OS_OS_BOOT_H

// TwlSDK OS boot information (the boot info block in the shared area at 0x02fffc40).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 OS_GetBootType(void);
void *OS_GetBootInfo(void);
s32 OS_IsAvailableWireless(void);    // src/sdk/os/os_runon_checks.c, a thunk out of the ARM9 image
s32 OS_IsForceDisableWireless(void); // same file and kind
s32 func_0218a5fc(void);
s32 func_0218a5d4(void);
s32 func_0218a570(void);
u32 OSi_InitCommon(u32 a, u32 b, u32 c, u32 d);
#ifdef __cplusplus
}
#endif

#endif
