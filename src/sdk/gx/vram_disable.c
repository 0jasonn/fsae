#include "global.h"
#include "types.h"
#include "sdk/gx/gx_vramcnt.h"

// Disables the VRAM bank record at sVramState (tail call).
void GX_DisableBankForLCDC(void) {
    disableBankForX_(sVramState);
}
