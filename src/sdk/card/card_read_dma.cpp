#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"

void CARDi_ReadRomWithDMA(void *taskPtr) {
    CardRomDmaTask *task = (CardRomDmaTask *)taskPtr;
    u32 interrupts = OS_DisableInterrupts();
    data_0217e004.activeDmaTask = task;
    OS_SetIrqFunction(0x80000, CARDi_DmaReadPageCallback);
    OS_ResetRequestIrqMask(0x80000);
    OS_EnableIrqMask(0x80000);
    OS_RestoreInterrupts(interrupts);
    data_0217dae0.dma->start(data_0217dae0.dmaChannel, (void *)0x04100010, task->destination, 0x200);
    CARDi_StartRomPageTransfer(task->page);
}
