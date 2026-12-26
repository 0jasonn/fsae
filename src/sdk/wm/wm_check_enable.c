#include "global.h"
#include "types.h"
#include "sdk/wm/wm_system.h"
#include "sdk/os/os_boot.h"

// WMi_CheckEnableFlag() (0x0201f39c): 1 when the two platform queries (0x02019968 and 0x02019974) report that WM may be
// enabled, else 0.
s32 WMi_CheckEnableFlag(void) {
    if (OS_IsAvailableWireless() == 1 && OS_IsForceDisableWireless() == 0) {
        return 1;
    }
    return 0;
}
