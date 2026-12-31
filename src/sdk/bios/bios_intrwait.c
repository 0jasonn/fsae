#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void IntrWait(void) {
    nofralloc
    swi 0x4
    bx lr
}
#pragma thumb off
