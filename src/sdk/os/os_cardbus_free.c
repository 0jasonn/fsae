#include "global.h"
#include "types.h"
#include "sdk/os/cardbus_lock_api.h"

// Hands the card bus to the ARM7 (bit 11 of EXMEMCNT).
void OSi_FreeCardBus(void) {
    *(volatile u16 *)0x04000204 |= 0x800;
}
