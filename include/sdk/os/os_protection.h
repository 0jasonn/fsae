#ifndef SDK_OS_OS_PROTECTION_H
#define SDK_OS_OS_PROTECTION_H

// TwlSDK OS CP15 helpers: DTCM and the protection unit (MPU) regions.
#include "types.h"

// Access functions of the protection regions (sdk/os/mpu_api.h), by region
extern void (*OSi_ProtectionRegionSetterTable[8])(u32 value);
extern u32 (*OSi_ProtectionRegionGetterTable[8])(void);

#ifdef __cplusplus
extern "C" {
#endif
void OS_EnableDTCM(void);
u32 OS_GetDTCMAddress(void);
void OS_EnableProtectionUnit(void);
void OS_DisableProtectionUnit(void);
void OS_SetProtectionRegionParam(u32 region, u32 value);
void OS_SetProtectionRegionEx(u32 region, u32 address, u32 size); // size: region size code (0x16 = 4 KB ...)
#ifdef __cplusplus
}
#endif

#endif
