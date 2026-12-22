#include "sdk/card/card.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_terminate.h"

// Takes the CARD resource lock for owner at level, waiting until it is free. The same owner may take it again at the
// same level (counted).
#pragma optimize_for_size on
void CARDi_AcquireLock(u32 owner, u32 level) {
    CardLock *lock = &data_0217dae0;
    u32 state = OS_DisableInterrupts();

    if (lock->owner == (s32)owner) {
        if (lock->level != (s32)level) {
            OS_Terminate();
        }
    } else {
        while (lock->owner != -3) {
            Os_LinkThreadAndFlush(&lock->queue);
        }
        lock->owner = owner;
        lock->level = level;
    }
    lock->count++;
    OS_RestoreInterrupts(state);
}
