#include "sdk/card/card.h"
#include "sdk/os/os_irq.h"

// Waits until no card task is running and, with flag set, claims the task with the given completion callback. Returns
// TRUE if the command result is 0.
s32 CARDi_WaitForTask(void *work, u32 flag, void (*callback)(void *), void *arg) {
    CardLock *self = (CardLock *)work;
    u32 interruptState = OS_DisableInterrupts();
    while (self->flags & 4) {
        OS_SleepThread(&self->waitQueue);
    }
    if (flag) {
        self->completion = callback;
        self->flags |= 4;
        self->completionArg = arg;
    }
    OS_RestoreInterrupts(interruptState);
    return *(u32 *)self->commandArea == 0;
}
