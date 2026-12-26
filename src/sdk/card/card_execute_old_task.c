#include "sdk/card/card_task.h"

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
