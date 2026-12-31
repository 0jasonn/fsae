#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm void Mod(void) {
    nofralloc
    swi 0x9
    mov r0, r1
    bx lr
}
#pragma thumb off
