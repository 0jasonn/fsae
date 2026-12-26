#ifndef SDK_OS_OS_RESET_H
#define SDK_OS_OS_RESET_H

// TwlSDK OS reset: receives the ARM7's reset command over PXI.
#include "types.h"

extern u16 OSi_IsResetInitialized; // set once OS_InitReset has run

#ifdef __cplusplus
extern "C" {
#endif
void OS_InitReset(void);
#ifdef __cplusplus
}
#endif

#endif
