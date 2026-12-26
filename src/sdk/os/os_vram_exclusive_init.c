#include "sdk/os/os_vram_exclusive.h"

// Clears the VRAM exclusive-use bookkeeping.
void OSi_InitVramExclusive(void) {
    s32 i;
    OSi_VramExclusive = 0;
    for (i = 0; i < 9; i++) {
        OSi_VramLockId[i] = 0;
    }
}
