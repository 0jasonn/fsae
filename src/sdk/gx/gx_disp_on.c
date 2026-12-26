#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
void GX_DispOn(void) {
    GXi_DisplayState.isDispOn = 1;
    if (GXi_SavedDispMode != 0) {
        *(volatile u32 *)0x4000000 = (*(volatile u32 *)0x4000000 & ~0x30000) | (GXi_SavedDispMode << 16);
    } else {
        *(volatile u32 *)0x4000000 = *(volatile u32 *)0x4000000 | 0x10000;
    }
}
