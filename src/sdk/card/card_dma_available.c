#include "sdk/card/card.h"
#include "sdk/os/os_protection.h"

// Returns TRUE if a ROM read can use DMA: channel 0 to 3, a non-zero size, a 32-byte aligned destination outside ITCM
// and DTCM, and ROM address and size multiples of 0x200.
s32 CARDi_IsRomDmaAvailable(u32 channel, void *destination, u32 romAddress, u32 size) {
    BOOL allowed = FALSE;
    BOOL outsideDtcm = FALSE;
    BOOL outsideItcm = FALSE;
    u32 dest = (u32)destination;
    if (channel <= 3 && size != 0 && !(dest & 31)) {
        BOOL test = TRUE;
        if (dest + size > 0x01ff8000 && dest < 0x02000000) {
            test = FALSE;
        }
        if (test) outsideItcm = TRUE;
    }
    if (outsideItcm) {
        BOOL test = TRUE;
        if (dest + size > OS_GetDTCMAddress() && dest < OS_GetDTCMAddress() + 0x4000) {
            test = FALSE;
        }
        if (test) outsideDtcm = TRUE;
    }
    if (outsideDtcm && !((romAddress | size) & 0x1ff)) {
        allowed = TRUE;
    }
    return allowed;
}
