#include "engine/functions.h"
#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void CpuFastSet(void) {
    nofralloc
    swi 0xc
    bx lr
}
#pragma thumb off
