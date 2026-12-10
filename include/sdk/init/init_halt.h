#ifndef SDK_INIT_INIT_HALT_H
#define SDK_INIT_INIT_HALT_H

// Thumb helpers next to the start-up code (src/sdk/init/init_halt.c).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
// Endless loop the start-up code ends in (reached through INITi_JumpToHaltLoop).
void INITi_HaltLoop(void);
// Outside the ARM9 image (needs a linker symbol).
s32 func_02187338(void);
s32 func_02005470(void *arg); // thumb; the argument is not used
#ifdef __cplusplus
}
#endif

#endif
