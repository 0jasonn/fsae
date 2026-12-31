#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void BitUnPack(void) {
    nofralloc
    swi 0x10
    bx lr
}
#pragma thumb off
