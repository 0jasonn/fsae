#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void Sqrt(void) {
    nofralloc
    swi 0xd
    bx lr
}
#pragma thumb off
