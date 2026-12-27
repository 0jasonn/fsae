#include "global.h"
#include "types.h"
#include "sdk/os/cardbus_lock_api.h"
#include "sdk/os/os_wrap_api.h"

// Tries to take a lock word for lockId without also disabling FIQ; control runs when it is taken.
s32 LockWord_TryLock(u16 lockId, OsLockWord *lock, void (*control)(void)) {
    return OSi_DoTryLockByWord(lockId, lock, control, 0);
}

// Releases the card bus lock word at 0x02ffffe0 and hands the card bus over with OSi_FreeCardBus.
s32 CardBus_Release(u16 lockId) {
    return Os_DoUnlockByWordWrap(lockId, (OsLockWord *)0x2ffffe0, OSi_FreeCardBus);
}

// Tries to take the card bus lock word at 0x02ffffe0; returns 0 on success.
s32 CardBus_Acquire(u16 lockId) {
    return LockWord_TryLock(lockId, (OsLockWord *)0x2ffffe0, OSi_AllocateCardBus);
}
