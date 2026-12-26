#include "global.h"
#include "types.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/pm/pm.h"

#define CARD_ROMCTRL (*(volatile u32 *)0x40001a4)

// Saves each DMA channel's control word and waits for (or stops) the transfer that is running on it.
void PMi_PreSleepForDma(void) {
    u32 dmaNo;
    u32 mode;
    volatile u32 *control;

    for (dmaNo = 0; dmaNo <= 3; dmaNo++) {
        PMi_SavedDmaControl[dmaNo] = *(volatile u32 *)(0x4000000 + dmaNo * 12 + 0xb8);
        mode = *(volatile u32 *)(0x4000000 + dmaNo * 12 + 0xb8) & 0x38000000;
        control = (volatile u32 *)(0x4000000 + (dmaNo * 12 + 0xb8));
        switch (mode) {
        case 0x28000000:
            while (CARD_ROMCTRL & 0x80000000) {
            }
            break;
        case 0x18000000:
        case 0x20000000:
            MI_WaitDma(dmaNo);
            break;
        default:
            if (!(*control & 0x2000000)) {
                MI_WaitDma(dmaNo);
            } else {
                MI_StopDma(dmaNo);
            }
            break;
        }
        PMi_PreSleepForNDma(dmaNo);
    }
}
