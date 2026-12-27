#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
#include "sdk/pm/pm.h"

// Turns the main display off, saving its display mode, and tells the PM library.
void GX_DispOff(void) {
    volatile u32 *dispcnt = (volatile u32 *)0x4000000;
    u32 value = *dispcnt;

    GXi_DisplayState.isDispOn = 0;
    GXi_SavedDispMode = (value & 0x30000) >> 16;
    *dispcnt = value & ~0x30000;
    PMi_SetDispOffCount();
}
