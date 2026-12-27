#include "sdk/init/init_halt.h"

// Thumb helpers next to the start-up code: a query of the DSi-mode platform support (the callee lies outside the ARM9
// image) and the endless loop the start-up code ends in.
#pragma thumb on
s32 FSi_OverrideRomArchive(void *arg) {
    if (FSi_OverrideRomArchive_arm9i() != 0) {
        return 1;
    }
    return 0;
}

// Loops forever; the start-up code ends up here through INITi_JumpToHaltLoop.
asm void INITi_HaltLoop(void) {
    nofralloc
L_halt:
    b L_halt
}
#pragma thumb off
