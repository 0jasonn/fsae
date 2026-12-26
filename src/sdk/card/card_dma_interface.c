#include "sdk/card/card_task.h"

extern u8 cardDmaInterface[];
extern u8 cardNDmaInterface[];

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
