#include "engine/functions.h"
#include "sdk/init/init_halt.h"

// Thumb helpers next to the start-up code: a query of the DSi-mode platform support (the callee lies outside the ARM9
// image) and the endless loop the start-up code ends in.
#pragma thumb on
extern "C" {
s32 func_02005470(void *arg) {
    if (func_02187338() != 0) {
        return 1;
    }
    return 0;
}

asm void INITi_HaltLoop(void) {
    nofralloc
L_halt:
    b L_halt
}
}
#pragma thumb off
