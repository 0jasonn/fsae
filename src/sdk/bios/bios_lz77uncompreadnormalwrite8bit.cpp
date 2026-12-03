#include "engine/functions.h"
#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void LZ77UnCompReadNormalWrite8bit(void) {
    nofralloc
    swi 0x11
    bx lr
}
#pragma thumb off
