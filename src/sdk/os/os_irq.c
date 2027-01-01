#include "global.h"
#include "types.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/os/os_wrap_api.h"

// Interrupt dispatch of the DMA, NDMA and timer sources: the shared callback body (OSi_IrqCallback), the stubs that
// vector to it (OSi_IrqDma0..OSi_IrqNDma3), the IRQ table set-up and the DMA callback registration.

// Interrupt number of each entry of OSi_IrqCallbackInfo: DMA 0-3, NDMA 0-3, timers 0-3
static u16 sIrqBits[] = {
    8, 9, 10, 11,
    28, 29, 30, 31,
    3, 4, 5, 6,
};

// Common interrupt handler body for the DMA / NDMA / timer stubs (OSi_IrqDma0..OSi_IrqTimer3): takes the registered callback
// out of its table entry (one-shot), runs it, marks the interrupt in the IRQ-check word and, unless the entry asked to stay
// enabled, masks the source again. Follows OS_WaitIrq in the ROM (0x02016c80).
void OSi_IrqCallback(u32 channel) {
    void (*callback)(void *);
    u32 irqBit;
    irqBit = 1 << sIrqBits[channel];
    callback = OSi_IrqCallbackInfo[channel].callback;
    OSi_IrqCallbackInfo[channel].callback = NULL;
    if (callback != NULL) {
        callback(OSi_IrqCallbackInfo[channel].argument);
    }
    OS_IRQ_CHECK_FLAG |= irqBit;
    if (OSi_IrqCallbackInfo[channel].enable == 0) {
        OS_DisableIrqMask(irqBit);
    }
}

// OSi_IrqDma0: runs the DMA 0 interrupt callback (OSi_IrqCallback(0)).
void OSi_IrqDma0(void) {
    OSi_IrqCallback(0);
}

// Interrupt dispatch stubs: each hardware DMA / NDMA / timer interrupt vectors here and tail-calls OSi_IrqCallback with
// its channel number (0-3 DMA, 4-7 NDMA, 8-11 timers; channel 0 is the function before OSi_IrqDma1).

// DMA 1 interrupt: runs its registered callback.
void OSi_IrqDma1(void) {
    OSi_IrqCallback(1);
}

// DMA 2 interrupt: runs its registered callback.
void OSi_IrqDma2(void) {
    OSi_IrqCallback(2);
}

// DMA 3 interrupt: runs its registered callback.
void OSi_IrqDma3(void) {
    OSi_IrqCallback(3);
}

// Timer 0 interrupt: runs its registered callback.
void OSi_IrqTimer0(void) {
    OSi_IrqCallback(8);
}

// Timer 1 interrupt: runs its registered callback.
void OSi_IrqTimer1(void) {
    OSi_IrqCallback(9);
}

// Timer 2 interrupt: runs its registered callback.
void OSi_IrqTimer2(void) {
    OSi_IrqCallback(10);
}

// Timer 3 interrupt: runs its registered callback.
void OSi_IrqTimer3(void) {
    OSi_IrqCallback(11);
}

// NDMA 0 interrupt: runs its registered callback.
void OSi_IrqNDma0(void) {
    OSi_IrqCallback(4);
}

// NDMA 1 interrupt: runs its registered callback.
void OSi_IrqNDma1(void) {
    OSi_IrqCallback(5);
}

// NDMA 2 interrupt: runs its registered callback.
void OSi_IrqNDma2(void) {
    OSi_IrqCallback(6);
}

// NDMA 3 interrupt: runs its registered callback.
void OSi_IrqNDma3(void) {
    OSi_IrqCallback(7);
}

// Clears the thread queue that OS_WaitIrq sleeps on.
void OS_InitIrqTable(void) {
    OSi_IrqThreadQueue.tail = NULL;
    OSi_IrqThreadQueue.head = NULL;
}

// Registers function as the handler for every interrupt source in mask. DMA (bits 8-11), NDMA (28-31) and timer (3-6)
// sources go to the callback table entries 0-3, 4-7 and 8-11; the others to OS_IRQTable.
void OS_SetIrqFunction(u32 mask, void (*function)(void)) {
    s32 bit;
    s32 index;
    IrqCallbackEntry *entry;

    for (bit = 0; bit < 32; bit++) {
        if (mask & 1) {
            entry = NULL;
            if (bit >= 8 && bit <= 11) {
                index = bit - 8;
                entry = &OSi_IrqCallbackInfo[index];
            } else if (bit >= 28 && bit <= 31) {
                index = bit - 24;
                entry = &OSi_IrqCallbackInfo[index];
            } else if (bit >= 3 && bit <= 6) {
                index = bit + 5;
                entry = &OSi_IrqCallbackInfo[index];
            } else {
                OS_IRQTable[bit] = function;
            }
            if (entry != NULL) {
                entry->argument = NULL;
                entry->enable = 1;
                entry->callback = (void (*)(void *))function;
            }
        }
        mask >>= 1;
    }
}

// Installs callback for a DMA channel's interrupt and enables it; entry->enable remembers whether it was enabled before.
void OSi_EnterDmaCallback(u32 channel, void (*callback)(void *), void *argument) {
    u32 bit = 1 << (channel + 8);
    OSi_IrqCallbackInfo[channel].callback = callback;
    OSi_IrqCallbackInfo[channel].argument = argument;
    OSi_IrqCallbackInfo[channel].enable = OS_EnableIrqMask(bit) & bit;
}

