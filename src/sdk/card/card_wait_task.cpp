#include "sdk/card/card.h"
#include "sdk/os/os_irq.h"

s32 CARDi_WaitForTask(void *work, u32 flag, void (*callback)(void *), void *arg) {
    CardLock *self = (CardLock *)work;
    u32 interruptState = OS_DisableInterrupts();
    while (self->flags & 4) {
        Os_LinkThreadAndFlush(&self->waitQueue);
    }
    if (flag) {
        self->completion = callback;
        self->flags |= 4;
        self->completionArg = arg;
    }
    OS_RestoreInterrupts(interruptState);
    return *(u32 *)self->commandArea == 0;
}
