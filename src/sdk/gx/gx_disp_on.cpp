#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
void GX_DispOn(void) {
    data_020dfb7c.isDispOn = 1;
    if (data_02129824 != 0) {
        *(volatile u32 *)0x4000000 = (*(volatile u32 *)0x4000000 & ~0x30000) | (data_02129824 << 16);
    } else {
        *(volatile u32 *)0x4000000 = *(volatile u32 *)0x4000000 | 0x10000;
    }
}
