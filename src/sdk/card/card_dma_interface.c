#include "sdk/card/card_task.h"

extern u8 cardDmaInterface[];
extern u8 cardNDmaInterface[];

// Returns the start/stop functions for DMA number mode (0 to 3, plus 0x10 for NDMA), or NULL for other numbers.
void *CARDi_GetDmaInterface(u32 mode) {
    void *interface = NULL;
    u32 secondary;

    if ((mode & 0x10) != 0) {
        secondary = 1;
    } else {
        secondary = 0;
    }

    mode &= ~0x10;
    if (mode <= 3) {
        interface = cardDmaInterface;
        if (secondary != 0) {
            interface = cardNDmaInterface;
        }
    }
    return interface;
}
