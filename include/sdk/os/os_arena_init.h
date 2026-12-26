#ifndef WIP_OS_ARENA_INIT_H
#define WIP_OS_ARENA_INIT_H

// Used by OS_GetInitArenaLo (scratch/agentT2/ok/OS_GetInitArenaLo.cpp).
#include "types.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/device_flags_api.h"

// Start of the TWL extended main memory arena. The ROM loads 0x0d000000 from the literal pool (relocation against a symbol
// at that address, needs an absolute symbol in symbols.txt), not as a mov immediate.
extern u8 SDK_SECTION_ARENA_EX_START[];

#endif
