#include "engine/functions.h"
#include "engine/task_state_api.h"
#include "game/ringbuf_printf.h"

extern OsMutex data_02127480; // the mutex of lock region 7 (&Task_LockMutex + 7)
typedef void (*TaskSlotFunc)(s32 slot);
extern TaskSlotFunc signal_funcs[];

// raise(signal): signals 1 to 7. Under lock region 7 reads the handler and resets it to the default, unless it is ignored
// (1). The default action (0) ends the program with exit(0), except for signal 1; otherwise the handler is called.
s32 raise(s32 slot) {
    TaskSlotFunc entry;
    s32 index;

    if (slot < 1 || slot > 7) {
        return -1;
    }
    if (OS_TryLockMutex(&data_02127480) == 0) {
        Task_LockOwnerTag[7] = OSi_ThreadInfo.current->id;
        Task_LockDepth[7] = 1;
    } else {
        if (Task_LockOwnerTag[7] == OSi_ThreadInfo.current->id) {
            Task_LockDepth[7] += 1;
        } else {
            OS_LockMutex(&data_02127480);
            Task_LockOwnerTag[7] = OSi_ThreadInfo.current->id;
            Task_LockDepth[7] = 1;
        }
    }
    index = slot - 1;
    entry = signal_funcs[index];
    if (entry != (TaskSlotFunc)1) {
        signal_funcs[index] = 0;
    }
    Task_LockDepth[7] -= 1;
    if (Task_LockDepth[7] == 0) {
        OS_UnlockMutex(&data_02127480);
    }
    if (entry == (TaskSlotFunc)1 || (entry == 0 && slot == 1)) {
        return 0;
    }
    if (entry == 0) {
        exit(0);
    }
    entry(slot);
    return 0;
}
