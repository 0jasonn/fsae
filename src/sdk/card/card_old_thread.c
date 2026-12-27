#include "sdk/card/card.h"
#include "sdk/card/card_task.h"
#include "sdk/os/os_interrupts.h"

// Body of the CARD thread: sleeps until a task is posted (flag 8), runs it, and repeats.
void CARDi_OldTypeTaskThread(void *unused) {
    void *queue = 0;
    CardLock *work = &cardi_common;
    u32 async = 0;
    for (;;) {
        u32 irq = OS_DisableInterrupts();
        for (;;) {
            if (work->flags & 8) break;
            OS_SleepThread(queue);
        }
        OS_RestoreInterrupts(irq);
        CARDi_ExecuteOldTypeTask(work->currentTask, async);
    }
}
