// OSi_UnlockMutexCore 0x0201832c: MATCH (ROUND 19, T2). Tricks: the mutex type temp doubles as the condition temp
// (`type != (mutexType = ...)`), local order state/mutexType/word/released/current, volatile re-read of lockWord in the
// owner case + both cases spelled out (gives the ROM reload and the `b` to the next instruction), thread cleared before
// lockWord.
#include "global.h"
#include "types.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_mutex.h"
#include "sdk/os/os_thread.h"


// Drops one lock level (kind type, or any kind when type is 0); when the last level goes, hands the mutex back and wakes
// the waiters. The lock word is re-read in the owner-checked case through a volatile access (the ROM reloads it there
// and merges the common tail with the other case with a branch to the next instruction), and both cases are written out.
void OSi_UnlockMutexCore(OsMutex *mutex, u32 type) {
    u32 state = OS_DisableInterrupts();
    u32 mutexType;
    u32 word;
    BOOL released = FALSE;
    OsThread *current = OSi_ThreadInfo.current;

    if (type != 0 && type != (mutexType = mutex->lockWord & 0xff000000)) {
        OS_RestoreInterrupts(state);
        return;
    }
    word = mutex->lockWord;
    mutexType = word & 0xff000000;
    switch (mutexType) {
    case 0x10000000:
    case 0x30000000:
        if (mutex->thread != current) {
            break;
        }
        word = *(volatile u32 *)&mutex->lockWord;  // reloaded after the owner check
        word = mutexType | ((word - 1) & 0x00ffffff);
        mutex->lockWord = word;
        if ((word & 0x00ffffff) == 0) {
            released = TRUE;
        }
        break;
    case 0x20000000:
        word = mutexType | ((word - 1) & 0x00ffffff);
        mutex->lockWord = word;
        if ((word & 0x00ffffff) == 0) {
            released = TRUE;
        }
        break;
    default:
        OS_RestoreInterrupts(state);
        return;
    }
    if (released) {
        OSi_DequeueItem(current, mutex);
        mutex->thread = NULL;
        mutex->lockWord = OS_MUTEX_SET_TYPE(mutex->lockWord, 0);
        OS_WakeupThread(&mutex->queue);
    }
    OS_RestoreInterrupts(state);
}

