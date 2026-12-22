#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fs/fs_rom.h"

// CARDi_ReadRom (0x020a44ac). Waits for the card task, records the transfer and reads with
// DMA when the CPU reader is selected and the range allows it (waiting for it unless async), otherwise on the card
// thread.
void CARDi_ReadRom(u32 dmaNo, u32 source, void *destination, u32 length, void (*callback)(FSArchive *), FSArchive *arg,
                   s32 async) {
    CardTaskWork *work = &data_0217dae0;

    CARDi_GetWork();
    if ((CARDi_GetAccessLevel() & 4) == 0) {
        OS_Terminate();
    }
    CARDi_WaitForTask(work, 1, (void (*)(void *))callback, arg);
    work->dma = (CardDmaInterface *)CARDi_GetDmaInterface(dmaNo);
    work->dmaChannel = work->dma != NULL ? (dmaNo & 3) : -1;
    if (work->dmaChannel <= 3) {
        work->dma->stop(work->dmaChannel);
    }
    work->romAddress = source + data_0217e004.romBase;
    work->destination = destination;
    work->transferSize = length;
    data_0217e004.task.completion = (void (*)(u32))CARDi_DmaReadDone;
    data_0217e004.task.completionValue = 0;
    data_0217e004.task.page = work->romAddress;
    data_0217e004.task.destination = destination;
    data_0217e004.task.remaining = length;
    data_0217e004.task.unk_18 = 0;
    if (data_0217e004.readFunction == CARDi_ReadRomWithCPU &&
        CARDi_IsRomDmaAvailable(work->dmaChannel, destination, data_0217e004.task.page, length)) {
        u32 interrupts = OS_DisableInterrupts();
        if (data_0217e004.useICache != 0) {
            CARDi_ICInvalidateSmart(work->destination, work->transferSize, work->icInvalidateThreshold);
        }
        if (data_0212498c.unk_00 != 0) {
            CARDi_DCInvalidateSmart(work->destination, work->transferSize, work->dcInvalidateThreshold);
        }
        OS_RestoreInterrupts(interrupts);
        CARDi_ReadRomWithDMA(&data_0217e004.task);
        if (!async) {
            CARDi_WaitAsyncThunk();
        }
    } else {
        if (data_0217e004.useICache != 0) {
            CARDi_ICInvalidateSmart(work->destination, work->transferSize, work->icInvalidateThreshold);
        }
        CARDi_ExecuteOldTypeTask((void (*)(void *))CARDi_ReadRomSyncCore, async);
    }
}
