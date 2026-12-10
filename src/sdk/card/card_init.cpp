#include "sdk/card/card_task.h"
#include "sdk/mi/mi_memory.h"

void CARD_Init(void) {
    CardLock *work = &data_0217dae0;
    if (work->flags) return;
    work->flags = 1;
    if (OS_GetBootType() == 1) MI_CpuCopy8((void *)0x02fffe00, (void *)0x02fffa80, 0x160);
    work->romAddress = 0;
    work->destination = 0;
    work->transferSize = 0;
    work->dmaChannel = -1;
    work->dma = 0;
    work->icInvalidateThreshold = 0x400;
    work->dcInvalidateThreshold = 0x2400;
    data_0217e004.romBase = 0;
    work->priority = 4;
    CARDi_InitResourceLock();
    work->completion = 0;
    work->completionArg = 0;
    work->waitQueue.tail = 0;
    work->waitQueue.head = 0;
    OS_CreateThread(&work->thread, CARDi_OldTypeTaskThread, 0, &work->currentTask, 0x400, work->priority);
    OS_WakeupThreadDirect(&work->thread);
    CARDi_InitCommand();
    CARDi_InitRom();
    if (OS_GetBootType() == 1) CARDi_SetWorkPtr((void *)1);
    CARD_InitPulledOutCallback();
}
