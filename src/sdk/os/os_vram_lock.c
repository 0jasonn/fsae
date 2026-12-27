#include "global.h"
#include "types.h"
#include "sdk/os/os_vram_exclusive.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/frame_asm.h"

// Locks the VRAM banks in the mask for lockId; returns 0 and locks nothing if another ID holds one of them.
u32 OSi_TryLockVram(u16 banks, u16 lockId) {
    u32 irq;
    u32 locked;
    u32 pending;
    s32 bank;
    u32 clear;

    irq = OS_DisableInterrupts();
    locked = banks & OSi_VramExclusive;
    for (;;) {
        bank = 31 - Bits_CountLeadingZeros(locked);
        if (bank < 0) {
            break;
        }
        clear = ~(1 << bank);
        locked &= clear;
        if (OSi_VramLockId[bank] != lockId) {
            OS_RestoreInterrupts(irq);
            return 0;
        }
    }
    pending = banks & 0x1ff;
    for (;;) {
        bank = 31 - Bits_CountLeadingZeros(pending);
        if (bank < 0) {
            break;
        }
        pending &= ~(1 << bank);
        OSi_VramLockId[bank] = lockId;
        OSi_VramExclusive |= 1 << bank;
    }
    OS_RestoreInterrupts(irq);
    return 1;
}

// Unlocks the banks in the mask that lockId holds.
void OSi_UnlockVram(u16 banks, u16 lockId) {
    u32 locked;
    u32 irq;
    s32 bank;
    u32 clear;

    irq = OS_DisableInterrupts();
    locked = banks & OSi_VramExclusive & 0x1ff;
    for (;;) {
        bank = 31 - Bits_CountLeadingZeros(locked);
        if (bank < 0) {
            break;
        }
        clear = ~(1 << bank);
        locked &= clear;
        if (OSi_VramLockId[bank] == lockId) {
            OSi_VramLockId[bank] = 0;
            OSi_VramExclusive &= clear;
        }
    }
    OS_RestoreInterrupts(irq);
}
