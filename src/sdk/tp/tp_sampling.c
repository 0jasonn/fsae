#include "global.h"
#include "types.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/tp/tp.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/card/card_task.h"

// Sends the two command words of the auto sampling request: the frequency, then the V-count position.
static inline BOOL TpSendAutoStart(u32 vCount, u32 frequency) {
    if (PXI_SendWordByFifo(6, (frequency & 0xff) | 0x100 | 0x2000000, 0) < 0) {
        return FALSE;
    }
    if (PXI_SendWordByFifo(6, vCount | 0x10000 | 0x1000000, 0) < 0) {
        return FALSE;
    }
    return TRUE;
}

// TP_RequestAutoSamplingStartAsync(vCount, frequency, buffer, bufferSize) (0x0201c2d8): clears the sample buffer and
// asks the ARM7 to start auto sampling. On a send failure the error flag is set and the callback told (command 1,
// result 4).
void TP_RequestAutoSamplingStartAsync(u32 vCount, u32 frequency, TpSample *buffer, u32 bufferSize) {
    u32 i;
    u32 savedIrq;
    u8 sent;

    data_0212b8e4.buffer = buffer;
    data_0212b8e4.latestIndex = 0;
    data_0212b8e4.frequency = frequency;
    data_0212b8e4.bufferSize = bufferSize;
    for (i = 0; i < bufferSize; i++) {
        data_0212b8e4.buffer[i].touch = 0;
    }
    savedIrq = OS_DisableInterrupts();
    sent = TpSendAutoStart(vCount, frequency);
    if (!sent) {
        OS_RestoreInterrupts(savedIrq);
        data_0212b8e4.errorFlags |= 2;
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(1, 4, 0);
        }
        return;
    }
    data_0212b8e4.busyFlags |= 2;
    data_0212b8e4.errorFlags &= ~2;
    OS_RestoreInterrupts(savedIrq);
}

// TP_RequestAutoSamplingStopAsync() (0x0201c3e0): asks the ARM7 to stop auto sampling.
void TP_RequestAutoSamplingStopAsync(void) {
    u32 savedIrq = OS_DisableInterrupts();
    u8 sent = 0;

    if (PXI_SendWordByFifo(6, 0x3000200, 0) >= 0) {
        sent = 1;
    }
    if (sent == 0) {
        OS_RestoreInterrupts(savedIrq);
        data_0212b8e4.errorFlags |= 4;
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(2, 4, 0);
        }
        return;
    }
    data_0212b8e4.busyFlags |= 4;
    data_0212b8e4.errorFlags &= ~4;
    OS_RestoreInterrupts(savedIrq);
}

u32 TP_GetLatestIndexInAuto(void) {
    return data_0212b8e4.latestIndex;
}
