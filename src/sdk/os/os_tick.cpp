#include "global.h"
#include "types.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_tick.h"

// Reads the 64-bit tick count: the saved upper bits (kept in OsTickState) plus the timer 0 counter, adding one to the saved
// part when the timer overflow interrupt is pending but not yet counted.
u64 OS_GetTick(void) {
    u32 irq;
    volatile u16 countLow;
    volatile u64 countHigh;
    volatile OsTickState *tick = &data_02129c60;

    irq = OS_DisableInterrupts();
    countLow = *(volatile u16 *)0x04000100;
    countHigh = tick->counter & 0x0000FFFFFFFFFFFFULL;
    if ((*(volatile u32 *)0x04000214 & 8) && !(countLow & 0x8000)) {
        countHigh++;
    }
    OS_RestoreInterrupts(irq);
    return (countHigh << 16) | countLow;
}
