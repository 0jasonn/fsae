#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"

void CARDi_DmaReadPageCallback(void) {
    CardRomDmaTask *task = data_0217e004.activeDmaTask;
    if (task == NULL) return;
    task->page += 0x200;
    task->destination = (u8 *)task->destination + 0x200;
    task->remaining -= 0x200;
    if (task->remaining != 0) {
        CARDi_StartRomPageTransfer(task->page);
        return;
    }
    data_0217dae0.dma->stop(data_0217dae0.dmaChannel);
    OS_DisableIrqMask(0x80000);
    OS_ResetRequestIrqMask(0x80000);
    data_0217e004.activeDmaTask = NULL;
    CARDi_CheckPulledOutCore(CARDi_ReadRomIDCore());
    if (task->completion != NULL) task->completion(task->completionValue);
}
