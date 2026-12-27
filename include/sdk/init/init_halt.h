#ifndef SDK_INIT_INIT_HALT_H
#define SDK_INIT_INIT_HALT_H

// Thumb helpers next to the start-up code (src/sdk/init/init_halt.c).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
// Endless loop the start-up code ends in (reached through INITi_JumpToHaltLoop).
void INITi_HaltLoop(void);
// Outside the ARM9 image (address in linker_symbols.lcf).
s32 FSi_OverrideRomArchive_arm9i(void);
s32 FSi_OverrideRomArchive(void *arg); // thumb; the argument is not used
#ifdef __cplusplus
}
#endif

#endif
