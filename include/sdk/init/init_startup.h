#ifndef SDK_INIT_INIT_STARTUP_H
#define SDK_INIT_INIT_STARTUP_H

// ARM9 start-up helpers (src/sdk/init/init_startup.c). The assembly ones take their arguments in r0-r2 and are not
// callable from C with a normal prototype.
#include "types.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/init/init_halt.h"

#ifdef __cplusplus
extern "C" {
#endif
void Entry(void);
void INITi_JumpToHaltLoop(void);
void INITi_CpuClear32(void);
void INITi_InitCoprocessor(void);
void INITi_ShelterStaticInitializer(void);
void INITi_CallStaticInitializers(void);
void INITi_UncompressBackward(void);
u32 INITi_IsRunOnTwl(void);
void INITi_Copy32(void);
void INITi_Fill32(void);
void INITi_InitRegion(void);
// Not decompiled yet.
void INITi_DoAutoload(void);

// Reset code blocks that Entry copies to ITCM and runs (dsd names, not decompiled yet), the IRQ handler Entry installs
// (ITCM), and the build/module information block whose words 0xc and 0x10 are the BSS start and end.
void func_02005008(void);
void func_02005030(void);
void func_01ff80f0(void);
extern u32 BuildInfo[];
#ifdef __cplusplus
}
#endif

#endif
