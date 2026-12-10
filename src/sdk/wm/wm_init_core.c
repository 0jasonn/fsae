// WmInitCore (0x0201e974): rebuilt as C against the owner headers (WmWork fields, MIi_DmaFill32); needs #pragma optimization_level 2 and a separate loop variable for the command-block loop.
#include "types.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_message.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/wm/wm_system.h"

#pragma optimization_level 2
s32 WmInitCore(void *work, u32 dmaNo, u32 size) {
    u32 irq;
    s32 i;
    s32 j;

    irq = OS_DisableInterrupts();
    if (WM_CheckInitialized() != 3) {
        OS_RestoreInterrupts(irq);
        return 3;
    }
    if (data_0212b960.initialized != 0) {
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
    Engine_Relay0201a070();
    if (!PXI_IsCallbackReady(10, 1)) {
        OS_RestoreInterrupts(irq);
        return 4;
    }
    DC_InvalidateRange(work, size);
    MIi_DmaFill32(dmaNo, work, 0, size, 1);
    data_0212b960.work = (WmWork *)work;
    data_0212b960.work->arm7Buf = (u32 *)((u8 *)work + 0x200);
    data_0212b960.work->status = (WmStatusBlock *)((u8 *)data_0212b960.work->arm7Buf + 0x300);
    data_0212b960.work->fifo9to7 = (u32 *)((u8 *)data_0212b960.work->status + 0x800);
    data_0212b960.work->fifo7to9 = (u32 *)((u8 *)data_0212b960.work->fifo9to7 + 0x100);
    WmClearFifoRecvFlag();
    data_0212b960.work->dmaNo = dmaNo;
    data_0212b960.work->connectedAids = 0;
    data_0212b960.work->aid = 0;
    for (i = 0; i < 16; i++) {
        data_0212b960.work->portCallbackTable[i] = NULL;
        data_0212b960.work->portCallbackArgument[i] = NULL;
    }
    OS_InitMessageQueue(&data_0212b978, data_0212b998, 10);
    for (j = 0; j < 10; j++) {
        data_0212ba20[j].command = 0x8000;
        DC_StoreRange(&data_0212ba20[j], 2);
        OS_SendMessage(&data_0212b978, &data_0212ba20[j], 1);
    }
    PXI_SetFifoRecvCallback(10, func_0201eedc);
    data_0212b960.initialized = 1;
    OS_RestoreInterrupts(irq);
    return 0;
}
