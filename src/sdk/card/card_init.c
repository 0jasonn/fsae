#include "sdk/card/card_task.h"
#include "sdk/mi/mi_memory.h"

// Initializes the CARD library once: resets the work area, starts the CARD thread, sets up commands, ROM reading and
// the pull-out callback. When booted from a card (boot type 1) also copies the own ROM header and enables the card.
void CARD_Init(void) {
    CardLock *work = &cardi_common;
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
    cardRomState.romBase = 0;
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
    if (OS_GetBootType() == 1) CARD_Enable((void *)1);
    CARD_InitPulledOutCallback();
}
