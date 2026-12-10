#include "global.h"
#include "types.h"
#include "sdk/os/cardbus_lock_api.h"

// Card bus lock control function: gives the card bus to this CPU (clears the card access-rights bit of MEMCNT, setting
// the card power bit first for the second card slot mode).
void OSi_AllocateCardBus(void) {
    if (((*(volatile u16 *)0x4004010 & 0xc) >> 2) == 2) {
        *(volatile u32 *)0x40001a4 |= 0x20000000;
    }
    *(volatile u16 *)0x4000204 = *(volatile u16 *)0x4000204 & ~0x800;
}
