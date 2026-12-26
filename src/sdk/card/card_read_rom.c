#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fs/fs_rom.h"

// CARDi_ReadRom (0x020a44ac). Waits for the card task, records the transfer and reads with
// DMA when the CPU reader is selected and the range allows it (waiting for it unless async), otherwise on the card
// thread.
void CARDi_ReadRom(u32 dmaNo, u32 source, void *destination, u32 length, void (*callback)(FSArchive *), FSArchive *arg,
                   s32 async) {
    CardTaskWork *work = &cardi_common;

    CARD_CheckEnabled();
    if ((CARDi_GetAccessLevel() & 4) == 0) {
        OS_Terminate();
    }
    CARDi_WaitForTask(work, 1, (void (*)(void *))callback, arg);
    work->dma = (CardDmaInterface *)CARDi_GetDmaInterface(dmaNo);
    work->dmaChannel = work->dma != NULL ? (dmaNo & 3) : -1;
    if (work->dmaChannel <= 3) {
        work->dma->stop(work->dmaChannel);
    }
    work->romAddress = source + cardRomState.romBase;
    work->destination = destination;
    work->transferSize = length;
    cardRomState.task.completion = (void (*)(u32))CARDi_DmaReadDone;
    cardRomState.task.completionValue = 0;
    cardRomState.task.page = work->romAddress;
    cardRomState.task.destination = destination;
    cardRomState.task.remaining = length;
    cardRomState.task.unk_18 = 0;
    if (cardRomState.readFunction == CARDi_ReadRomWithCPU &&
        CARDi_IsRomDmaAvailable(work->dmaChannel, destination, cardRomState.task.page, length)) {
        u32 interrupts = OS_DisableInterrupts();
        if (cardRomState.useICache != 0) {
            CARDi_ICInvalidateSmart(work->destination, work->transferSize, work->icInvalidateThreshold);
        }
        if (cardRomCacheState.invalidateDCache != 0) {
            CARDi_DCInvalidateSmart(work->destination, work->transferSize, work->dcInvalidateThreshold);
        }
        OS_RestoreInterrupts(interrupts);
        CARDi_ReadRomWithDMA(&cardRomState.task);
        if (!async) {
            CARDi_WaitAsyncThunk();
        }
    } else {
        if (cardRomState.useICache != 0) {
            CARDi_ICInvalidateSmart(work->destination, work->transferSize, work->icInvalidateThreshold);
        }
        CARDi_ExecuteOldTypeTask((void (*)(void *))CARDi_ReadRomSyncCore, async);
    }
}
