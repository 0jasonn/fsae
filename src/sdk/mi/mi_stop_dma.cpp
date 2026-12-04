#include "global.h"
#include "types.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/mi/mi_dma.h"

typedef volatile u32 vu32;

// Stops a DMA channel: clears the start timing and enable bits of its control register (the extra reads let the
// hardware settle). For channel 0 the registers are then reprogrammed with a one-word transfer from 0 to 0.
void MI_StopDma(u32 dmaNo) {
    u32 irq = OS_DisableInterrupts();
    vu32 *control = (vu32 *)(0x4000000 + dmaNo * 12 + 0xb8);
    u32 dummy;

    *control = *control & ~0x3a000000;
    *control = *control & ~0x80000000;
    dummy = *control;
    dummy = *control;
    if (dmaNo == 0) {
        vu32 *regs = (vu32 *)(0x4000000 + dmaNo * 12 + 0xb0);
        regs[0] = 0;
        regs[1] = 0;
        regs[2] = 0x81400001;
    }
    OS_RestoreInterrupts(irq);
}
