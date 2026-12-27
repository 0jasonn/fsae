#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
// Turns the main display on again in the saved display mode (mode 1 if none was saved).
void GX_DispOn(void) {
    GXi_DisplayState.isDispOn = 1;
    if (GXi_SavedDispMode != 0) {
        *(volatile u32 *)0x4000000 = (*(volatile u32 *)0x4000000 & ~0x30000) | (GXi_SavedDispMode << 16);
    } else {
        *(volatile u32 *)0x4000000 = *(volatile u32 *)0x4000000 | 0x10000;
    }
}
