#include "engine/functions.h"
#include "engine/task_state_api.h"
#include "game/ringbuf_printf.h"

extern OsMutex data_02127480; // the mutex of lock region 7 (&Task_LockMutex + 7)
typedef void (*TaskSlotFunc)(s32 slot);
extern TaskSlotFunc data_021277b4[];

// TaskSlot_Release(slot) (0x0200813c): slots 1 to 7. Under lock region 7 reads the slot entry and clears it unless it
// is 1. An entry of 0 (other than slot 1) flushes the task first; a callback entry is called with the slot.
s32 TaskSlot_Release(s32 slot) {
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
            OS_LockMutexFromWToR(&data_02127480);
            Task_LockOwnerTag[7] = OSi_ThreadInfo.current->id;
            Task_LockDepth[7] = 1;
        }
    }
    index = slot - 1;
    entry = data_021277b4[index];
    if (entry != (TaskSlotFunc)1) {
        data_021277b4[index] = 0;
    }
    Task_LockDepth[7] -= 1;
    if (Task_LockDepth[7] == 0) {
        OS_UnlockMutex(&data_02127480);
    }
    if (entry == (TaskSlotFunc)1 || (entry == 0 && slot == 1)) {
        return 0;
    }
    if (entry == 0) {
        Task_Flush(0);
    }
    entry(slot);
    return 0;
}
