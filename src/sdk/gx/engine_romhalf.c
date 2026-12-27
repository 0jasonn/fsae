#include "global.h"
#include "types.h"
#include "sdk/gx/engine_romhalf.h"
#include "sdk/gx/gx.h"

// Returns the display-on flag that GX_DispOn and GX_DispOff keep.
u16 GX_IsDispOn(void) {
    return GXi_DisplayState.isDispOn;
}
