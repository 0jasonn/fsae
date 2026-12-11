#include "sdk/os/os_lock.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/bios/bios_call.h"
#include "global.h"
#include "types.h"
#include "sdk/os/os_wrap_api.h"
#include "sdk/mi/frame_asm.h"

// Lock words: take (OSi_DoLockByWord), release (OSi_DoUnlockByWord) and try (OSi_DoTryLockByWord) a lock word, and the
// wrappers that leave FIQ enabled.

// Takes a lock word, waiting until it is free.
s32 OSi_DoLockByWord(u16 lockId, OsLockWord *lock, void (*control)(void), u32 disableFiq) {
    s32 lastFlag = OSi_DoTryLockByWord(lockId, lock, control, disableFiq);
    if (lastFlag > 0) {
        do {
            WaitByLoop(0x400);
            lastFlag = OSi_DoTryLockByWord(lockId, lock, control, disableFiq);
        } while (lastFlag > 0);
    }
    return lastFlag;
}

// Calls OSi_DoLockByWord with FIQ left enabled.
s32 Os_DoLockByWordWrap(u16 lockId, OsLockWord *lock, void (*control)(void)) {
    return OSi_DoLockByWord(lockId, lock, control, 0);
}

// Releases a lock word held by lockId; -2 when another owner holds it.
s32 OSi_DoUnlockByWord(u16 lockId, OsLockWord *lock, void (*control)(void), u32 disableFiq) {
    u32 irq;

    if (lockId != lock->ownerId) {
        return -2;
    }
    if (disableFiq) {
        irq = OS_DisableInterrupts_IrqAndFiq();
    } else {
        irq = OS_DisableInterrupts();
    }
    lock->ownerId = 0;
    if (control) {
        control();
    }
    lock->lockFlag = 0;
    if (disableFiq) {
        OS_RestoreInterrupts_IrqAndFiq(irq);
    } else {
        OS_RestoreInterrupts(irq);
    }
    return 0;
}

// Calls OSi_DoUnlockByWord with FIQ left enabled.
s32 Os_DoUnlockByWordWrap(u16 lockId, OsLockWord *lock, void (*control)(void)) {
    return OSi_DoUnlockByWord(lockId, lock, control, 0);
}

// Tries to take a lock word with swp and returns the previous lock flag.
s32 OSi_DoTryLockByWord(u16 lockId, OsLockWord *lock, void (*control)(void), u32 disableFiq) {
    u32 irq;
    s32 lastFlag;

    if (disableFiq) {
        irq = OS_DisableInterrupts_IrqAndFiq();
    } else {
        irq = OS_DisableInterrupts();
    }
    lastFlag = Swp_Exchange(lockId, &lock->lockFlag);
    if (lastFlag == 0) {
        if (control) {
            control();
        }
        lock->ownerId = lockId;
    }
    if (disableFiq) {
        OS_RestoreInterrupts_IrqAndFiq(irq);
    } else {
        OS_RestoreInterrupts(irq);
    }
    return lastFlag;
}
