#ifndef SDK_INIT_INIT_STARTUP_H
#define SDK_INIT_INIT_STARTUP_H

// ARM9 start-up helpers (src/sdk/init/init_startup.cpp). The assembly ones take their arguments in r0-r2 and are not
// callable from C with a normal prototype.
#include "types.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/init/init_halt.h"

extern "C" {
void INITi_JumpToHaltLoop(void);
void INITi_CpuClear32(void);
void INITi_InitCoprocessor(void);
void INITi_ShelterStaticInitializer(void);
void INITi_CallStaticInitializers(void);
void INITi_UncompressBackward(void);
u32 INITi_IsRunOnTwl(void);
void INITi_Copy32(void);
void INITi_Fill32(void);
}

#endif
