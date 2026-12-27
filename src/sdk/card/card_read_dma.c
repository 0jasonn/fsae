#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"

// Starts a DMA ROM read for the task: installs the card transfer interrupt, starts the DMA from the card data register
// and starts the first page.
void CARDi_ReadRomWithDMA(void *taskPtr) {
    CardRomDmaTask *task = (CardRomDmaTask *)taskPtr;
    u32 interrupts = OS_DisableInterrupts();
    cardRomState.activeDmaTask = task;
    OS_SetIrqFunction(0x80000, CARDi_DmaReadPageCallback);
    OS_ResetRequestIrqMask(0x80000);
    OS_EnableIrqMask(0x80000);
    OS_RestoreInterrupts(interrupts);
    cardi_common.dma->start(cardi_common.dmaChannel, (void *)0x04100010, task->destination, 0x200);
    CARDi_StartRomPageTransfer(task->page);
}
