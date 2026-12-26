#ifndef SDK_NWM_NWM_H
#define SDK_NWM_NWM_H

// TwlSDK NWM library (DSi wireless).
#include "types.h"

extern u8 nwmInitialized; // non-zero once the NWM layer is initialised

#ifdef __cplusplus
extern "C" {
#endif
u32 NWMi_CheckInitialized(void);
#ifdef __cplusplus
}
#endif

#endif
