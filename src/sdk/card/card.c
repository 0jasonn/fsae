#include "sdk/card/card.h"
#include "sdk/os/cardbus_lock_api.h"
#include "sdk/os/os_terminate.h"
#include "sdk/os/os_irq.h"

// NitroSDK CARD library: the enable flag, the ROM headers and the lock of the card bus and its resource.

// Returns the CARD work pointer set by CARD_Enable, NULL while the card is not enabled.
void *CARD_IsEnabled(void) {
    return *(void **)CARDi_EnableFlag;
}

// Asserts that the CARD work pointer has been installed.
void CARD_CheckEnabled(void) {
    if (CARD_IsEnabled() == NULL) {
        OS_Terminate();
    }
}

// Stores the CARD work pointer, which marks the card as enabled.
void CARD_Enable(void *work) {
    *(void **)CARDi_EnableFlag = work;
}

// Returns the address of the card ROM header area.
void *CARD_GetRomHeader(void) {
    return (void *)0x02fffa80;
}

// Returns the address of the own ROM header.
void *CARD_GetOwnRomHeader(void) {
    return (void *)0x02fffe00;
}

// Returns the address of the own TWL ROM header.
void *CARD_GetOwnRomHeaderTWL(void) {
    return (void *)0x02ffe000;
}

// Locks the card bus: takes the resource lock, then waits for the bus condition.
void CARD_LockRom(u16 value) {
    CardLockEvent ev;

    CARDi_AcquireLock(value, 1);
    OS_InitEvent(&ev.event);
    OS_CreateVAlarm(&ev.alarm);
    ev.fn = (s32 (*)(void *))CARDi_LockBusCondition;
    ev.arg = &value;
    CARDi_PollLockByVAlarm(&ev);
    OS_WaitEventEx(&ev.event, 1, 0, 1);
}

// Releases the card bus and then the CARD resource lock for lock ID value.
void CARD_UnlockRom(u16 value) {
    CardBus_Release(value);
    CARDi_ReleaseLock(value, 1);
}

// Takes the CARD resource lock for owner at level, waiting until it is free. The same owner may take it again at the
// same level (counted).
// No reset: it stays on to the end of the file (with a reset after CARDi_AcquireLock, CARD_LockRom no longer matches).
#pragma optimize_for_size on
void CARDi_AcquireLock(u32 owner, u32 level) {
    CardLock *lock = &cardi_common;
    u32 state = OS_DisableInterrupts();

    if (lock->owner == (s32)owner) {
        if (lock->level != (s32)level) {
            OS_Terminate();
        }
    } else {
        while (lock->owner != -3) {
            OS_SleepThread(&lock->queue);
        }
        lock->owner = owner;
        lock->level = level;
    }
    lock->count++;
    OS_RestoreInterrupts(state);
}

// Drops one count of the CARD resource lock; at zero frees it and wakes the waiting threads. Terminates the system if
// owner or level do not match the holder.
void CARDi_ReleaseLock(u32 owner, u32 level) {
    CardLock *lock = (&cardi_common);
    u32 state = OS_DisableInterrupts();

    if (lock->owner != (s32)owner || lock->count == 0) {
        OS_Terminate();
    } else {
        if (lock->level != (s32)level) {
            OS_Terminate();
        }
        if (--lock->count == 0) {
            lock->owner = -3;
            lock->level = 0;
            OS_WakeupThread(&lock->queue);
        }
    }
    OS_RestoreInterrupts(state);
}

// Returns the access level from the boot type and the TWL card header flags: 7 when booted from a card (boot type 1),
// otherwise bits for the media type (4), the game card (1) and the NAND (2).
s32 CARDi_GetAccessLevel(void) {
    CardRomHeader *header;
    s32 level = 0;
    s32 useFlags;

    if (OS_GetBootType() == 1) {
        level = 7;
    } else {
        header = (CardRomHeader *)CARD_GetOwnRomHeaderTWL();
        useFlags = 0;
        if (header->f8) {
            level |= 4;
            useFlags = 1;
        } else if (header->f5) {
            useFlags = 1;
        }
        if (useFlags != 0) {
            if (header->f15) {
                level |= 1;
            }
            if (header->f16) {
                level |= 2;
            }
        }
    }
    return level;
}
