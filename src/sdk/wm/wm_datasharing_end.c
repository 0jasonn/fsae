#include "sdk/wm/wm_system.h"
#include "sdk/wm/wm_datasharing.h"

// WM_EndDataSharing (0x02020518): stops data sharing on the given work block.
s32 WM_EndDataSharing(void *buf) {
    WmDataSharing *sharing = (WmDataSharing *)buf;

    if (sharing == NULL) {
        return 6;
    }
    if (sharing->aidBitmap == 0) {
        return 3;
    }
    WM_SetPortCallback(sharing->port, 0, 0);
    sharing->aidBitmap = 0;
    sharing->state = 0;
    return 0;
}
