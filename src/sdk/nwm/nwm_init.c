#include "global.h"
#include "types.h"
#include "sdk/nwm/nwm.h"

u32 NWMi_CheckInitialized(void) {
    if (nwmInitialized != 0) {
        return 0;
    }
    return 3;
}
