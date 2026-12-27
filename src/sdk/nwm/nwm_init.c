#include "global.h"
#include "types.h"
#include "sdk/nwm/nwm.h"

// Returns 0 if the NWM library has been initialized, else 3.
u32 NWMi_CheckInitialized(void) {
    if (nwmInitialized != 0) {
        return 0;
    }
    return 3;
}
