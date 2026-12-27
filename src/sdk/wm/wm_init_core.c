#include "types.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_message.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/wm/wm_system.h"

// Needs #pragma optimization_level 2 and a separate loop variable for the command-block loop (for the match).

// Sets up the wireless library on a work buffer (32-byte aligned, main RAM) with DMA dmaNo. Returns 0, 3 for a wrong
// state, 4 if the ARM7 is not ready, or 6 for a bad argument.
#pragma optimization_level 2
s32 WmInitCore(void *work, u32 dmaNo, u32 size) {
    u32 irq;
    s32 i;
    s32 j;

    irq = OS_DisableInterrupts();
    if (WMi_CheckNwmInitialized() != 3) {
        OS_RestoreInterrupts(irq);
        return 3;
    }
    if (wmState.initialized != 0) {
        OS_RestoreInterrupts(irq);
        return 3;
    }
    if (work == NULL) {
        OS_RestoreInterrupts(irq);
        return 6;
    }
    if (OS_IsOnVram(work) || OS_IsOnExtendedMainMemory(work)) {
        OS_RestoreInterrupts(irq);
        return 6;
    }
    if (dmaNo > 3) {
        OS_RestoreInterrupts(irq);
        return 6;
    }
    if ((u32)work & 0x1f) {
        OS_RestoreInterrupts(irq);
        return 6;
    }
    PXI_Init();
    if (!PXI_IsCallbackReady(10, 1)) {
        OS_RestoreInterrupts(irq);
        return 4;
    }
    DC_InvalidateRange(work, size);
    MIi_DmaFill32(dmaNo, work, 0, size, 1);
    wmState.work = (WmWork *)work;
    wmState.work->arm7Buf = (u32 *)((u8 *)work + 0x200);
    wmState.work->status = (WmStatusBlock *)((u8 *)wmState.work->arm7Buf + 0x300);
    wmState.work->fifo9to7 = (u32 *)((u8 *)wmState.work->status + 0x800);
    wmState.work->fifo7to9 = (u32 *)((u8 *)wmState.work->fifo9to7 + 0x100);
    WmClearFifoRecvFlag();
    wmState.work->dmaNo = dmaNo;
    wmState.work->connectedAids = 0;
    wmState.work->aid = 0;
    for (i = 0; i < 16; i++) {
        wmState.work->portCallbackTable[i] = NULL;
        wmState.work->portCallbackArgument[i] = NULL;
    }
    OS_InitMessageQueue(&wmBufMsgQueue, wmBufMsg, 10);
    for (j = 0; j < 10; j++) {
        wmFifoBuf[j].command = 0x8000;
        DC_StoreRange(&wmFifoBuf[j], 2);
        OS_SendMessage(&wmBufMsgQueue, &wmFifoBuf[j], 1);
    }
    PXI_SetFifoRecvCallback(10, WmReceiveFifo);
    wmState.initialized = 1;
    OS_RestoreInterrupts(irq);
    return 0;
}
