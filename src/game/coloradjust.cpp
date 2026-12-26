#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/palette_buff.h"

// Functions in this file (module coloradjust, original names from the debug build):
//   MemClearFast (clears dst with MIi_CpuClearFast, declared in functions.h), SetColorAdjust (SetColorAdjust(unsigned long))

extern const u16 colorAdjustTable0[]; // colour adjust table 0
extern const u16 colorAdjustTable2[]; // colour adjust table 2

// MemClearFast (0x02029a50): clears size bytes at dst with the fast clear (value 0).
void MemClearFast(void *dst, u32 size) {
    MIi_CpuClearFast(0, dst, size);
}

// SetColorAdjust (0x02029a68): selects table 0 for mode 0, table 2 for mode 2 and no table otherwise.
void SetColorAdjust(u32 mode) {
    switch (mode) {
    case 0:
        colorAdjustTable = colorAdjustTable0;
        return;
    case 2:
        colorAdjustTable = colorAdjustTable2;
        return;
    default:
        colorAdjustTable = NULL;
        return;
    }
}
