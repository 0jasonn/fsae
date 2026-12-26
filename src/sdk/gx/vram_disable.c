#include "global.h"
#include "types.h"
#include "sdk/gx/gx_vramcnt.h"

// Disables the VRAM bank record at sVramState (tail call).
void Vram_DisableBankTail(void) {
    disableBankForX_(sVramState);
}
