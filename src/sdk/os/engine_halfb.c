#include "global.h"
#include "types.h"
#include "sdk/os/engine_halfb_api.h"
#include "sdk/os/os_tick.h"

// Returns the initialised flag of the tick state (OSi_TickState).

u16 OS_IsTickAvailable(void) {
    return OSi_TickState.initialised;
}
