#include "sdk/card/card.h"
#include "sdk/card/card_task.h"
#include "sdk/os/os_interrupts.h"

extern "C" void CARDi_OldTypeTaskThread(void *unused) {
    void *queue = 0;
    CardLock *work = &data_0217dae0;
    u32 async = 0;
    for (;;) {
        u32 irq = OS_DisableInterrupts();
        for (;;) {
            if (work->flags & 8) break;
            Os_LinkThreadAndFlush(queue);
        }
        OS_RestoreInterrupts(irq);
        CARDi_ExecuteOldTypeTask(work->currentTask, async);
    }
}
