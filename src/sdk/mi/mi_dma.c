#include "sdk/mi/mi_dma.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_irq.h"

typedef volatile u32 vu32;

// MI DMA helpers: the Copy/Fill calls wait for the channel, program it through MIi_DmaSetParameters and wait for the end.

// Fills size bytes with a word by DMA on channel dmaNo and waits for the end.
void MIi_DmaFill32(u32 dmaNo, void *dest, u32 data, u32 size, u32 flag) {
    volatile u32 *control;

    if (size == 0) {
        return;
    }
    control = (volatile u32 *)(0x4000000 + (dmaNo * 3 + 2) * 4 + 0xb0);
    while (*control & 0x80000000) {
    }
    if (flag) {
        MIi_DmaSetParameters(dmaNo, data, (u32)dest, (size >> 2) | 0x85000000, 0x12);
    } else {
        MIi_DmaSetParameters(dmaNo, data, (u32)dest, (size >> 2) | 0x05000000, 0x16);
    }
    while (*control & 0x80000000) {
    }
}

// Copies size bytes in words by DMA on channel dmaNo and waits for the end.
void MIi_DmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size, u32 flag) {
    volatile u32 *control;

    if (size == 0) {
        return;
    }
    Region_CheckNotIoOrRom(dmaNo, (u32)src, size, 0);
    control = (volatile u32 *)(0x4000000 + (dmaNo * 3 + 2) * 4 + 0xb0);
    while (*control & 0x80000000) {
    }
    if (flag) {
        MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0x84000000, 2);
    } else {
        MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0x04000000, 6);
    }
    while (*control & 0x80000000) {
    }
}

// Copies size bytes in halfwords by DMA on channel dmaNo and waits for the end.
void MIi_DmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size, u32 flag) {
    volatile u32 *control;

    if (size == 0) {
        return;
    }
    Region_CheckNotIoOrRom(dmaNo, (u32)src, size, 0);
    control = (volatile u32 *)(0x4000000 + (dmaNo * 3 + 2) * 4 + 0xb0);
    while (*control & 0x80000000) {
    }
    if (flag) {
        MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 1) | 0x80000000, 2);
    } else {
        MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, size >> 1, 6);
    }
    while (*control & 0x80000000) {
    }
}

// Starts a word copy by DMA and returns; callback, if given, is called when it is done (at once for size 0).
void MIi_DmaCopy32Async(u32 dmaNo, const void *src, void *dest, u32 size, void (*callback)(void *), void *argument,
                        u32 flag) {
    Region_CheckNotIoOrRom(dmaNo, (u32)src, size, 0);
    if (size == 0) {
        if (callback) {
            callback(argument);
        }
        return;
    }
    MI_WaitDma(dmaNo);
    if (callback) {
        OSi_EnterDmaCallback(dmaNo, callback, argument);
        if (flag) {
            MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0xc4000000, 0);
        } else {
            MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0x44000000, 4);
        }
    } else {
        if (flag) {
            MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0x84000000, 0);
        } else {
            MIi_DmaSetParameters(dmaNo, (u32)src, (u32)dest, (size >> 2) | 0x04000000, 4);
        }
    }
}

// Waits until DMA channel dmaNo has stopped; channel 0 is then rewritten with a dummy setting.
void MI_WaitDma(u32 dmaNo) {
    u32 irq = OS_DisableInterrupts();
    vu32 *control = (vu32 *)(0x4000000 + dmaNo * 12 + 0xb8);
    while (*control & 0x80000000) {
    }
    if (dmaNo == 0) {
        vu32 *p = (vu32 *)(0x4000000 + (dmaNo * 12 + 0xb0));
        *(vu32 *)(0x4000000 + dmaNo * 12 + 0xb0) = 0;
        p[1] = 0;
        p[2] = 0x81400001;
    }
    OS_RestoreInterrupts(irq);
}
