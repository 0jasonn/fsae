#include "engine/functions.h"
#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void RLUnCompReadByCallbackWrite16bit(void) {
    nofralloc
    swi 0x15
    bx lr
}
#pragma thumb off
