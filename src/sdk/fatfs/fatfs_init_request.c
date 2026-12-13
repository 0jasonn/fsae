// Matching note: data_020dfb3c is const-qualified so mwcc hoists the pointer's address and keeps the read after the first store; `head = tail = NULL` is OS_InitThreadQueue's form.
#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/os/os_interrupts.h"
#pragma optimization_level 2

void FATFSi_InitRequest(void) {
    OS_InitMutex(&data_021277e0.mutex);
    data_021277e0.wakeQueue.head = data_021277e0.wakeQueue.tail = NULL;
    data_021277e0.commandBuffer = data_020dfb3c;
    data_021277e0.emergencyBuffer = (FatfsRequest *)((u8 *)data_020dfb3c + 0x800);
    data_021277e0.pending = NULL;
    Engine_Relay0201a070();
    while (PXI_IsCallbackReady(0x14, 1) == 0) {
        OS_SpinWaitSysCycles(0x32);
    }
    PXI_SetFifoRecvCallback(0x14, FATFSi_PXICallback);
}
