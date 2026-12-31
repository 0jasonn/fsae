#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void VBlankIntrWait(void) {
    nofralloc
    mov r2, #0x0
    swi 0x5
    bx lr
}
#pragma thumb off
