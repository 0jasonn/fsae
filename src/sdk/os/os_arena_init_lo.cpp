// MATCHED (T2 round 20): OS_GetInitArenaLo 0x02018840. The ROM pools 0xd000000 as a relocation against a symbol, so the value is data_0d000000[] (declared in sdk/os/os_arena_init.h).
// NEEDS an absolute symbol data_0d000000 = 0x0d000000, defined like SDK_IRQ_STACKSIZE and SDK_SYS_STACKSIZE (linker script or symbols.txt; reviewer, T2 may not edit config/).
#include "sdk/os/os_arena_init.h"

void *OS_GetInitArenaLo(s32 id) {
    switch (id) {
    case 0:
        return (void *)0x21bfc60;
    case 2:
        if (data_02129b94.hasExtendedMemory == 0) {
            return 0;
        }
        if ((Device_InitFlags() & 0xf) == 4) {
            return 0;
        }
        return data_0d000000;
    case 3:
        return (void *)0x1ff82c0;
    case 4:
        return (void *)0x2fe0a00;
    case 5:
        return (void *)0x2fff000;
    case 6:
        return (void *)0x3040000;
    default:
        return 0;
    }
}
