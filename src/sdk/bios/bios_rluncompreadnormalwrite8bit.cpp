#include "engine/functions.h"
#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void RLUnCompReadNormalWrite8bit(void) {
    nofralloc
    swi 0x14
    bx lr
}
#pragma thumb off
