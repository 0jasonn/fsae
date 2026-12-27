#include "sdk/card/card_task.h"

// Runs a card task: with async set hands it to the CARD thread and returns 1, otherwise runs it on the caller and
// returns TRUE if the command result is 0.
s32 CARDi_ExecuteOldTypeTask(void (*task)(void *), u32 async) {
    CardTaskWork *work = &cardi_common;
    if (async) {
        OS_SetThreadPriority(&work->thread, work->priority);
        work->currentTask = task;
        work->flags |= 8;
        OS_WakeupThreadDirect(&work->thread);
    } else {
        task(work);
        CARDi_EndTask(work);
    }
    if (async) return 1;
    return *(u32 *)work->commandArea == 0;
}
