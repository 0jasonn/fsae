#include "global.h"
#include "types.h"
#include "sdk/gx/field_kind_api.h"

// Returns the level of a master brightness register as a signed value: 0 when off, positive for brightening (0x4000),
// negative for darkening (0x8000). The magnitude is read through a volatile pointer because the ROM reads it again.
s32 GXx_GetMasterBrightness_(u16 *field) {
    u16 form;

    form = (u16)(*field & 0xc000);
    if (form == 0) {
        return 0;
    }
    if (form == 0x4000) {
        return *(volatile u16 *)field & 0x1f;
    }
    if (form == 0x8000) {
        return -(*(volatile u16 *)field & 0x1f);
    }
    return 0;
}
