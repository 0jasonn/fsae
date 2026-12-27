#include "global.h"
#include "types.h"
#include "sdk/os/engine_halfb_api.h"
#include "sdk/os/os_tick.h"

// Returns TRUE once the tick counter has been initialized.
u16 OS_IsTickAvailable(void) {
    return OSi_TickState.initialised;
}
