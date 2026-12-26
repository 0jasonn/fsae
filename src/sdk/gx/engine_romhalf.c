#include "global.h"
#include "types.h"
#include "sdk/gx/engine_romhalf.h"
#include "sdk/gx/gx.h"

// Returns the display on flag GXi_DisplayState.


u16 GX_IsDispOn(void) {
    return GXi_DisplayState.isDispOn;
}
