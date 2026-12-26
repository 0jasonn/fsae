#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_state_api.h"
#include "engine/entry_update_api.h"
#include "engine/stub_api.h"
#include "game/ringbuf_printf.h"

// Task state record at data_02127280 (bss).
typedef struct TaskState {
    void (*pending)(void);    // 0x00: run and cleared by Task_Dispatch
    void (*callback)(void);    // 0x04: run once by Task_Flush while the task is not active
    s32 queued;           // 0x08: entries waiting in the table at Task_QueueTable
    u32 active;           // 0x0c
} TaskState;

extern TaskState data_02127280;
extern "C" void (*const Task_QueueTable[])(void);

extern "C" void Chain_Drain(void);

// Marks the task active and flushes it with flag 1.
void Task_Start(void) {
    TaskSlot_Release(1);
    data_02127280.active = 1;
    Task_Flush(1);
}

// When the task is not active, runs the pending callback once; then dispatches the queue with flag.
void Task_Flush(s32 flag) {
    if (data_02127280.active == 0) {
        Chain_Drain();
        if (data_02127280.callback != NULL) {
            data_02127280.callback();
            data_02127280.callback = NULL;
        }
    }
    Task_Dispatch(flag);
}

// Takes lock region 0 (recursive for the owning thread), runs the queued entries from the last one back, releases the
// lock, then runs the pending callback once and updates the entries.
void Task_Dispatch(s32 flag) {
    if (OS_TryLockMutex(&Task_LockMutex) == 0) {
        Task_LockOwnerTag[0] = OSi_ThreadInfo.current->id;
        Task_LockDepth[0] = 1;
    } else {
        if (Task_LockOwnerTag[0] == OSi_ThreadInfo.current->id) {
            Task_LockDepth[0] += 1;
        } else {
            OS_LockMutexFromWToR(&Task_LockMutex);
            Task_LockOwnerTag[0] = OSi_ThreadInfo.current->id;
            Task_LockDepth[0] = 1;
        }
    }
    while (data_02127280.queued > 0) {
        Task_QueueTable[--data_02127280.queued]();
    }
    Task_LockDepth[0] -= 1;
    if (Task_LockDepth[0] == 0) {
        OS_UnlockMutex(&Task_LockMutex);
    }
    if (data_02127280.pending != NULL) {
        data_02127280.pending();
        data_02127280.pending = NULL;
    }
    Entry_Update(NULL);
    Forward_0200b10c();
}
